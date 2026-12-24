/* --------------------------------------------------------------------
EXTREME TUXRACER - Real-Time 3D Action-Camera Startup Cinema
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "attract_intro.h"
#include "audio.h"
#include "ui_sound.h"
#include "course.h"
#include "course_render.h"
#include "env.h"
#include "font.h"
#include "game_ctrl.h"
#include "game_type_select.h"
#include "gui.h"
#include "models3d.h"
#include "ogl.h"
#include "shaders.h"
#include "particles.h"
#include "physics.h"
#include "textures.h"
#include "track_marks.h"
#include "tux.h"
#include "view.h"
#include "winsys.h"
#include <algorithm>
#include <cmath>

CAttractIntro AttractIntro;

namespace {

CControl camCtrl;
CControl tux1;
CControl tux2;
CCharShape* shape1 = nullptr;
CCharShape* shape2 = nullptr;

float sceneTime = 0.f;      // visual real-time clock (for logo/pulse/fades)
float actionTime = 0.f;     // simulation clock (slows smoothly during mid-air fish snag!)
bool courseReady = false;
bool fishSnagged = false;
bool logoChimePlayed = false;
float fishFlashTimer = 0.f;
TVector3d heroFishPos(0, 0, 0);

double baseStartX = 0.0;
double baseStartZ = -12.0;

// Smoothstep helper
float Smooth(float t) {
	t = clamp(0.f, t, 1.f);
	return t * t * (3.f - 2.f * t);
}

// Compute scripted penguin position + velocity + jump height along the clean center fairway
void EvalPenguinPath(float at, int idx, TVector3d& outPos, TVector3d& outVel,
                     double& outJumpH, double& outTurn, double& outRoll) {
	// Downhill speed (~24 m/s)
	const double speedZ = 24.0;
	double z = baseStartZ - speedZ * (double)at;

	// Dynamic carving S-curves down the slope
	double phase = (double)at * 1.65;
	double centerX = baseStartX + std::sin(phase) * 4.5 + std::sin(phase * 0.45) * 2.0;
	double lateralSep = (idx == 0)
		? (-1.45 - 0.55 * std::sin((double)at * 1.2))
		: ( 1.45 + 0.55 * std::cos((double)at * 1.1));
	double x = centerX + lateralSep;

	// Analytic horizontal velocity for realistic leaning/carving orientation
	double vx = std::cos(phase) * 4.5 * 1.65 + std::cos(phase * 0.45) * 2.0 * 0.74;
	double turn = clamp(-1.0, vx / 9.0, 1.0);

	// Hero jump window: actionTime in [3.95, 5.45] -> launches 3.5m high RIGHT OVER the low camera!
	double jumpH = 0.0;
	double vy_jump = 0.0;
	double roll = 0.0;
	const double jStart = (idx == 0) ? 3.95 : 4.08;
	const double jDur   = 1.45;
	if (at >= jStart && at <= jStart + jDur) {
		double u = (at - jStart) / jDur;
		double peakH = (idx == 0) ? 3.55 : 3.25;
		jumpH = peakH * std::sin(M_PI * u);
		vy_jump = (peakH * M_PI / jDur) * std::cos(M_PI * u);
		// Stylish barrel roll in mid-air!
		if (idx == 0) roll = u;          // full 360 roll as Tux snags the fish!
		else          roll = -u;         // opposite 360 roll by Trixi!
	}

	double gy = Course.FindYCoord(x, z);
	double gyAhead = Course.FindYCoord(x, z - 1.0);
	double slopeVy = (gyAhead - gy) * speedZ;

	outPos = TVector3d(x, gy + jumpH, z);
	outVel = TVector3d(vx, slopeVy + vy_jump, -speedZ);
	outJumpH = jumpH;
	outTurn = turn;
	outRoll = roll;
}

void ApplyCustomCamera(CControl& cam, const TVector3d& eye, const TVector3d& target, double rollDeg) {
	TVector3d dir = target - eye;
	if (dir.Length() < 1e-4) dir = TVector3d(0, 0, -1);
	dir.Norm();

	TVector3d worldUp(0.0, 1.0, 0.0);
	TVector3d right = CrossProduct(dir, worldUp);
	if (right.Length() < 1e-4) right = TVector3d(1.0, 0.0, 0.0);
	right.Norm();
	TVector3d up = CrossProduct(right, dir);
	up.Norm();

	// Apply dynamic Dutch-angle banking roll around camera forward axis
	if (std::fabs(rollDeg) > 0.01) {
		double rad = ANGLES_TO_RADIANS(rollDeg);
		double c = std::cos(rad);
		double s = std::sin(rad);
		TVector3d newUp = c * up + s * right;
		newUp.Norm();
		up = newUp;
	}

	cam.viewpos = eye;
	cam.viewdir = dir;
	cam.viewup  = up;

	TVector3d view_z = -dir;
	TVector3d view_x = CrossProduct(up, view_z);
	TVector3d view_y = CrossProduct(view_z, view_x);
	view_z.Norm();
	view_x.Norm();
	view_y.Norm();

	cam.view_mat = TMatrix<4, 4>(view_x, view_y, view_z);
	cam.view_mat[3][0] = eye.x;
	cam.view_mat[3][1] = eye.y;
	cam.view_mat[3][2] = eye.z;

	TMatrix<4, 4> vm = cam.view_mat.GetTransposed();
	vm[0][3] = 0; vm[1][3] = 0; vm[2][3] = 0;
	TVector3d vp = TransformPoint(vm, eye);
	vm[3][0] = -vp.x; vm[3][1] = -vp.y; vm[3][2] = -vp.z;
	glLoadMatrix(vm);
}

void PosePenguin(CControl& ctrl, CCharShape* sh, const TVector3d& pos, const TVector3d& vel,
                 double jumpH, double turn, double roll, float dt) {
	if (!sh) return;
	ctrl.cpos = pos;
	ctrl.cvel = vel;
	ctrl.turn_fact = turn;
	ctrl.turn_animation = turn;
	ctrl.roll_factor = roll;
	ctrl.flip_factor = 0.0;
	ctrl.is_braking = false;
	ctrl.cairborne = (jumpH > 0.15);

	TPlane surf = Course.GetLocalCoursePlane(pos);
	ctrl.plane_nml = surf.nml;
	double disp_y = pos.y + TUX_Y_CORR;
	sh->ResetNode(0);
	sh->TranslateNode(0, TVector3d(pos.x, disp_y, pos.z));
	sh->AdjustOrientation(&ctrl, std::max(dt, 0.016f), jumpH, surf.nml);

	double speed = vel.Length();
	double flap = (jumpH > 0.15) ? std::fmod(sceneTime * 2.2, 1.0) : 0.0;
	double pad  = (jumpH <= 0.15) ? std::fmod(sceneTime * 1.4, 1.0) : 0.0;
	sh->AdjustJoints(turn, false, pad, speed, TVector3d(0, 0, 0), flap);

	// Spray snow when carving on the ground
	if (jumpH <= 0.08 && param.perf_level > 1) {
		generate_particles(&ctrl, dt, pos, speed);
	}
}

void ResetCinemaCycle() {
	actionTime = 0.f;
	fishSnagged = false;
	fishFlashTimer = 0.f;
	tux1.orientation_initialized = false;
	tux2.orientation_initialized = false;
	clear_particles();
	init_track_marks();

	// Place the hero 3D herring right at Tux's exact jump apex (at = 4.65)!
	TVector3d apexPos, apexVel;
	double jh, tn, rl;
	EvalPenguinPath(4.65f, 0, apexPos, apexVel, jh, tn, rl);
	heroFishPos = apexPos + TVector3d(0.0, -0.15, 0.0);
}

void FinishIntroToMenu() {
	UiSound.PlayConfirm();
	State::manager.RequestEnterState(GameTypeSelect);
}

} // anonymous namespace

void CAttractIntro::Enter() {
	Winsys.ShowCursor(false);
	Winsys.RefreshJoysticks();

	sceneTime = 0.f;
	logoChimePlayed = false;
	courseReady = false;

	// Load default scenic slope ("bunny_hill" or first default course) for the live 3D intro
	TCourse* demoCourse = nullptr;
	auto it = Course.CourseLists.find("default");
	if (it != Course.CourseLists.end() && it->second.size() > 0) {
		Course.currentCourseList = &it->second;
		for (std::size_t i = 0; i < it->second.size(); i++) {
			if (it->second[i].dir == "bunny_hill") {
				demoCourse = &it->second[i];
				break;
			}
		}
		if (!demoCourse) demoCourse = &it->second[0];
	}

	shape1 = !Char.CharList.empty() ? Char.CharList[0].shape : nullptr;
	shape2 = (Char.CharList.size() > 1) ? Char.CharList[1].shape2 : (shape1 ? Char.CharList[0].shape2 : nullptr);

	if (demoCourse != nullptr) {
		g_game.course = demoCourse;
		g_game.mirrorred = false;
		g_game.light_id = 0; // Crisp sunny alpine lighting
		g_game.snow_id = 1;  // Gentle falling snow
		g_game.wind_id = 0;
		g_game.splitscreen = false;

		if (Course.LoadCourse(demoCourse)) {
			g_game.location_id = Course.GetEnv();
			Env.LoadEnvironment(g_game.location_id, 0);
			const TVector2d& sp = Course.GetStartPoint();
			baseStartX = sp.x;
			baseStartZ = sp.y - 8.0;
			courseReady = true;
		}
	}

	camCtrl.player_idx = 0;
	tux1.player_idx = 0;
	tux2.player_idx = 1;
	tux1.shape = shape1;
	tux2.shape = shape2;

	ResetCinemaCycle();

	if (courseReady) {
		TVector3d p1, v1; double jh, tn, rl;
		EvalPenguinPath(0.f, 0, p1, v1, jh, tn, rl);
		camCtrl.cpos = p1;
		InitSnow(&camCtrl);
		InitWind();
	}

	// Play joyful holiday carol during the live 3D action intro
	Music.Play("spunkyrace", true);
}

void CAttractIntro::Loop(float time_step) {
	float dt = std::min(time_step, 0.05f);
	sceneTime += dt;

	// Dramatic slow-motion ease right as Tux soars over the camera and snags the herring!
	float timeScale = 1.0f;
	if (actionTime >= 4.25f && actionTime <= 5.05f) {
		timeScale = 0.44f;
	}
	actionTime += dt * timeScale;
	g_game.time = sceneTime;

	if (fishFlashTimer > 0.f)
		fishFlashTimer = std::max(0.f, fishFlashTimer - dt);

	// Loop the live 3D downhill action smoothly if viewer stays on the title screen
	if (actionTime > 12.5f) {
		ResetCinemaCycle();
	}

	int W = (int)Winsys.resolution.width;
	int H = (int)Winsys.resolution.height;

	if (courseReady) {
		TVector3d p1, v1, p2, v2;
		double jh1, tn1, rl1, jh2, tn2, rl2;
		EvalPenguinPath(actionTime, 0, p1, v1, jh1, tn1, rl1);
		EvalPenguinPath(actionTime, 1, p2, v2, jh2, tn2, rl2);

		PosePenguin(tux1, shape1, p1, v1, jh1, tn1, rl1, dt * timeScale);
		PosePenguin(tux2, shape2, p2, v2, jh2, tn2, rl2, dt * timeScale);

		// Trigger mid-air fish snag right at Tux's jump apex!
		if (!fishSnagged && actionTime >= 4.63f) {
			fishSnagged = true;
			fishFlashTimer = 0.85f;
			Sound.Play("pickup1", 0);
			Sound.Play("pickup2", 0);
			Sound.Play("pickup3", 0);
			// Glittering golden-cyan mid-air sparkle burst where the fish was snatched!
			SpawnPickupBurst(heroFishPos);
		}

		// ---- 4-Shot Twisting Action Camera Choreography ----
		TVector3d midPos = 0.5 * (p1 + p2);
		TVector3d eye, target;
		double camRoll = 0.0;
		double fov = 66.0;

		if (actionTime < 2.2f) {
			// SHOT 1: Low sweeping banking orbit twisting around both penguins
			float u = Smooth(actionTime / 2.2f);
			double ang = -0.65 + u * 2.35; // sweeps from front-left across nose to side-right
			double dist = 4.6 - 1.2 * u;
			eye.x = midPos.x + std::sin(ang) * dist;
			eye.z = midPos.z - std::cos(ang) * dist;
			eye.y = Course.FindYCoord(eye.x, eye.z) + 1.05 + 0.55 * (1.0 - u);
			target = midPos + TVector3d(0.0, 0.55, -0.8);
			camRoll = -14.0 * std::sin(u * M_PI);
			fov = 68.0 + 4.0 * u;
		} else if (actionTime < 3.85f) {
			// SHOT 2: Whipping tight rival chase twist behind & beside Tux/Trixi
			float u = Smooth((actionTime - 2.2f) / 1.65f);
			double ang = 2.4 + u * 1.45; // twists sharply behind and around the opposite flank
			double dist = 3.4 + 0.6 * std::sin(u * M_PI);
			eye.x = midPos.x + std::sin(ang) * dist;
			eye.z = midPos.z - std::cos(ang) * dist;
			eye.y = Course.FindYCoord(eye.x, eye.z) + 1.25;
			target = midPos + TVector3d(0.0, 0.55, -2.2);
			camRoll = 16.0 * std::cos(u * M_PI);
			fov = 74.0;
		} else if (actionTime < 5.75f) {
			// SHOT 3: LOW HERO CAMERA — Penguins FLY RIGHT OVER TOP OF CAMERA + SNAG FISH IN MID-AIR!
			TVector3d apexP1, apexV1; double aj, atn, arl;
			EvalPenguinPath(4.65f, 0, apexP1, apexV1, aj, atn, arl);
			double camX = apexP1.x + 0.35;
			double camZ = apexP1.z + 1.1;
			double camGround = Course.FindYCoord(camX, camZ);
			float u = clamp(0.f, (actionTime - 3.85f) / 1.90f, 1.f);
			// Subtle dramatic drift right underneath Tux's belly as he soars overhead
			eye = TVector3d(camX - 0.5 * u, camGround + 0.58, camZ - 0.6 * u);
			target = p1 + TVector3d(0.0, 0.35, 0.0);
			camRoll = -12.0 + 24.0 * u; // twists smoothly as Tux flies directly overhead!
			fov = 72.0 - 8.0 * std::sin(u * M_PI); // slight heroic zoom at fish snag
		} else {
			// SHOT 4: Sweeping majestic pull-out + Title Logo Slam!
			float u = Smooth(std::min(1.f, (actionTime - 5.75f) / 2.4f));
			double ang = 3.14 + 0.35 * std::sin(sceneTime * 0.45);
			double dist = 4.2 + 3.2 * u;
			eye.x = midPos.x + std::sin(ang) * dist;
			eye.z = midPos.z - std::cos(ang) * dist;
			eye.y = Course.FindYCoord(eye.x, eye.z) + 1.8 + 1.4 * u;
			target = midPos + TVector3d(0.0, 0.8 + 0.5 * u, -5.0);
			camRoll = 4.0 * std::sin(sceneTime * 0.5);
			fov = 64.0;
		}

		camCtrl.cpos = midPos;
		update_particles(dt * timeScale);
		UpdateWind(dt);
		UpdateSnow(dt, &camCtrl);

		DisableScissor();
		Shaders.BeginSceneFBO(W, H);
		ClearRenderContext();
		ReshapeViewportFov(0, 0, W, H, fov);
		Env.SetupFog();
		ApplyCustomCamera(camCtrl, eye, target, camRoll);
		SetupViewFrustum(&camCtrl, (double)W / (double)std::max(1, H), fov);

		Env.DrawSkybox(camCtrl.viewpos);
		Env.DrawFog();
		Env.SetupLight();
		RenderCourse(&camCtrl);
		DrawTrees(&camCtrl);

		// Draw the gleaming spinning hero 3D fish floating at Tux's jump apex until snatched!
		if (!fishSnagged && actionTime >= 3.5f) {
			ScopedRenderMode rm(TUX);
			glDisable(GL_CULL_FACE);
			glEnable(GL_NORMALIZE);
			glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
			glEnable(GL_COLOR_MATERIAL);

			Shaders.BindProp(camCtrl.viewpos, PROP_MODE_HERRING, 0.f, 0.f, sceneTime);
			glPushMatrix();
			glTranslate(heroFishPos);
			glRotatef((float)std::fmod(sceneTime * 220.0, 360.0), 0.f, 1.f, 0.f);
			glScalef(0.85f, 0.85f, 0.85f);
			Models3D.Draw(MODEL_HERRING);
			glPopMatrix();
			Shaders.Unbind();

			// Soft golden-cyan collectible halo glow around the hero mid-air fish!
			glDisable(GL_LIGHTING);
			glDisable(GL_TEXTURE_2D);
			glEnable(GL_BLEND);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE);
			glDepthMask(GL_FALSE);
			glPushMatrix();
			glTranslate(heroFishPos);
			glRotatef((float)std::fmod(sceneTime * 110.0, 360.0), 0.f, 1.f, 0.f);
			glScalef(1.05f, 1.05f, 1.05f);
			Models3D.Draw(MODEL_HERRING_AURA);
			glPopMatrix();
			glDepthMask(GL_TRUE);
			glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
			glEnable(GL_LIGHTING);

			glDisable(GL_COLOR_MATERIAL);
			glEnable(GL_CULL_FACE);
		}

		draw_particles(&camCtrl);
		if (shape1) shape1->Draw();
		if (shape2) shape2->Draw();
		DrawSnow(&camCtrl);
		DisableScissor();
		Shaders.EndSceneFBOAndComposite(W, H, sceneTime);
	} else {
		ClearRenderContext();
	}

	// ---- Cinematic Overlay: Letterbox bars, Fish Snag Flash, Title Emblem Slam, Press Start ----
	{
		ScopedRenderMode rm(GUI);

		// Sleek cinematic letterbox bars during Shots 1–3, smoothly opening up in Shot 4
		float barFrac = 1.0f;
		if (sceneTime > 6.2f) {
			barFrac = 1.0f - Smooth((sceneTime - 6.2f) / 0.9f);
		}
		if (barFrac > 0.01f) {
			float barH = H * 0.085f * barFrac;
			sf::RectangleShape topBar(sf::Vector2f((float)W, barH));
			topBar.setPosition(0.f, 0.f);
			topBar.setFillColor(sf::Color(5, 10, 22, 235));
			Winsys.draw(topBar);

			sf::RectangleShape botBar(sf::Vector2f((float)W, barH));
			botBar.setPosition(0.f, (float)H - barH);
			botBar.setFillColor(sf::Color(5, 10, 22, 235));
			Winsys.draw(botBar);
		}

		// Golden radial sparkle flash on mid-air fish snag!
		if (fishFlashTimer > 0.f) {
			float fa = fishFlashTimer / 0.85f;
			sf::RectangleShape flash(sf::Vector2f((float)W, (float)H));
			flash.setPosition(0.f, 0.f);
			flash.setFillColor(sf::Color(255, 226, 120, (sf::Uint8)(fa * 70.f)));
			Winsys.draw(flash);
		}

		// Opening subtle subtitle card in Shot 1 (0.3s - 2.0s)
		if (sceneTime >= 0.3f && sceneTime <= 2.1f) {
			float a = 1.f;
			if (sceneTime < 0.7f) a = Smooth((sceneTime - 0.3f) / 0.4f);
			else if (sceneTime > 1.7f) a = 1.f - Smooth((sceneTime - 1.7f) / 0.4f);
			FT.SetSize((unsigned int)clamp(18.f, H * 0.032f, 30.f));
			FT.SetColor(sf::Color(252, 214, 102, (sf::Uint8)(a * 245.f)));
			FT.DrawString(CENTER, H * 0.85f, "WINTER HOLIDAY SPLIT-SCREEN EDITION");
		}

		// Hero Title Logo Slam at sceneTime >= 6.4s (when transitioning into Title Screen)
		if (sceneTime >= 6.4f) {
			if (!logoChimePlayed) {
				logoChimePlayed = true;
				UiSound.PlayLogoChime();
			}
			float u = clamp(0.f, (sceneTime - 6.4f) / 0.55f, 1.f);
			// Crisp console ease-out spring overshoot
			float inv = 1.f - u;
			float pop = 1.0f + 0.38f * inv * inv - 0.06f * std::sin(u * (float)M_PI);
			float alpha = Smooth(u * 1.4f);

			// Subtle dark sky gradient behind logo for razor contrast
			sf::RectangleShape topGrad(sf::Vector2f((float)W, H * 0.42f));
			topGrad.setPosition(0.f, 0.f);
			topGrad.setFillColor(sf::Color(8, 18, 36, (sf::Uint8)(alpha * 115.f)));
			Winsys.draw(topGrad);

			if (Tex.GetTexture(T_TITLE) != nullptr) {
				const sf::Texture& titleTex = Tex.GetSFTexture(T_TITLE);
				sf::Sprite logo(titleTex);
				float tw = (float)titleTex.getSize().x;
				float th = (float)titleTex.getSize().y;
				float baseW = std::min((float)W * 0.62f, 680.f * Winsys.scale);
				float sc = ((tw > 0.f) ? (baseW / tw) : 1.f) * pop;
				float bob = 4.f * std::sin((sceneTime - 6.4f) * 2.2f);
				logo.setScale(sc, sc);
				logo.setColor(sf::Color(255, 255, 255, (sf::Uint8)(alpha * 255.f)));
				logo.setPosition(((float)W - tw * sc) * 0.5f, H * 0.08f + bob);
				Winsys.draw(logo);
			}

			// Pulsing slanted "PRESS A OR START" console prompt
			if (sceneTime >= 7.0f) {
				float pulse = 0.72f + 0.28f * std::sin((sceneTime - 7.0f) * 4.2f);
				float pw = std::min((float)W * 0.44f, 400.f * Winsys.scale);
				float ph = std::max(48.f, 54.f * Winsys.scale);
				float px = ((float)W - pw) * 0.5f;
				float py = H * 0.79f;

				DrawSlantedPlate(px, py, pw, ph, 16.f * Winsys.scale,
				                 sf::Color(22, 82, 160, (sf::Uint8)(235.f * pulse)),
				                 sf::Color(10, 38, 86, (sf::Uint8)(245.f * pulse)),
				                 sf::Color(254, 215, 78, (sf::Uint8)(255.f * pulse)),
				                 2.6f, (sf::Uint8)(52.f * pulse));

				float bsc = std::min(1.1f, Winsys.scale);
				float bx = (float)W * 0.5f - 118.f * bsc;
				float by = py + (ph - 23.f * bsc) * 0.5f;
				bx = DrawButtonBadge(bx, by, "A", sf::Color(34, 197, 94), "OR", bsc);
				DrawButtonBadge(bx - 12.f * bsc, by, "START", sf::Color(56, 132, 224), "PLAY", bsc);
			}
		} else {
			// Subtle skip badge during the action shots
			float bsc = std::min(0.85f, Winsys.scale);
			DrawButtonBadge((float)W - 115.f * bsc, (float)H - 34.f * bsc, "A", sf::Color(34, 197, 94), "SKIP", bsc);
		}

		State::manager.DrawFadeOverlay();
	}

	ResetRenderMode();
	Reshape(W, H);
	Winsys.SwapBuffers();
}

void CAttractIntro::Keyb(sf::Keyboard::Key key, bool release, int x, int y) {
	if (release) return;
	FinishIntroToMenu();
}

void CAttractIntro::Mouse(int button, int state, int x, int y) {
	if (state == 1) FinishIntroToMenu();
}

void CAttractIntro::Jaxis(unsigned int joyId, sf::Joystick::Axis axis, float value) {
	(void)joyId; (void)axis; (void)value;
}

void CAttractIntro::Jbutt(unsigned int joyId, unsigned int button, bool pressed) {
	if (!pressed) return;
	State::manager.gamepad_active = true;
	FinishIntroToMenu();
}

void CAttractIntro::Exit() {
	clear_particles();
	init_track_marks();
}
