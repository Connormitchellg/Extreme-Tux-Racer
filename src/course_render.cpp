/* --------------------------------------------------------------------
EXTREME TUXRACER

Copyright (C) 1999-2001 Jasmin F. Patry (Tuxracer)
Copyright (C) 2010 Extreme Tux Racer Team

This program is free software; you can redistribute it and/or
modify it under the terms of the GNU General Public License
as published by the Free Software Foundation; either version 2
of the License, or (at your option) any later version.

This program is distributed in the hope that it will be useful,
but WITHOUT ANY WARRANTY; without even the implied warranty of
MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
GNU General Public License for more details.
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "textures.h"
#include "course_render.h"
#include "course.h"
#include "ogl.h"
#include "quadtree.h"
#include "particles.h"
#include "env.h"
#include "game_ctrl.h"
#include "physics.h"
#include "models3d.h"
#include "shaders.h"
#include <algorithm>
#include <cmath>

#define TEX_SCALE 6
static const bool clip_course = true;

void setup_course_tex_gen() {
	static const GLfloat xplane[4] = {1.f / TEX_SCALE, 0.f, 0.f, 0.f };
	static const GLfloat zplane[4] = {0.f, 0.f, 1.f / TEX_SCALE, 0.f };
	glTexGenfv(GL_S, GL_OBJECT_PLANE, xplane);
	glTexGenfv(GL_T, GL_OBJECT_PLANE, zplane);
}

void RenderCourse(const CControl *ctrl) {
	ScopedRenderMode rm(COURSE);
	setup_course_tex_gen();
	glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
	set_material(colWhite, colBlack, 1.0);
	if (ctrl == nullptr) ctrl = g_game.player->ctrl;
	UpdateQuadtree(ctrl->viewpos, param.course_detail_level);
	Shaders.BindTerrain(ctrl->viewpos, false, false);
	RenderQuadtree();
	Shaders.Unbind();
}

void DrawTrees(const CControl *ctrl) {
	if (ctrl == nullptr) ctrl = g_game.player->ctrl;

	double fwd_clip_limit = param.forward_clip_distance;
	double bwd_clip_limit = param.backward_clip_distance;

	// ---- Pass 0: Soft Grounded Contact Shadows under 3D Trees, Shrubs & Herrings ----
	{
		ScopedRenderMode rm(TUX);
		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		glDisable(GL_CULL_FACE);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glDepthMask(GL_FALSE);

		for (std::size_t i = 0; i < Course.CollArr.size(); i++) {
			if (clip_course) {
				if (ctrl->viewpos.z - Course.CollArr[i].pt.z > fwd_clip_limit) continue;
				if (Course.CollArr[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
			}
			float sr = (float)(Course.CollArr[i].diam * 0.58);
			glPushMatrix();
			glTranslate(Course.CollArr[i].pt);
			glScalef(sr, 1.f, sr);
			Models3D.Draw(MODEL_SHADOW_DISC);
			glPopMatrix();
		}

		for (std::size_t i = 0; i < Course.NocollArr.size(); i++) {
			if (Course.NocollArr[i].collectable == 0 || Course.NocollArr[i].type.drawable == false) continue;
			if (clip_course) {
				if (ctrl->viewpos.z - Course.NocollArr[i].pt.z > fwd_clip_limit) continue;
				if (Course.NocollArr[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
			}
			TModel3DType mtype;
			if (!Models3D.ClassifyItem(Course.NocollArr[i].type.name, mtype) || mtype != MODEL_HERRING)
				continue;
			float sr = (float)(Course.NocollArr[i].diam * 0.45);
			glPushMatrix();
			glTranslate(Course.NocollArr[i].pt);
			glScalef(sr, 1.f, sr);
			Models3D.Draw(MODEL_SHADOW_DISC);
			glPopMatrix();
		}

		glDepthMask(GL_TRUE);
		glEnable(GL_LIGHTING);
		glEnable(GL_CULL_FACE);
	}

	// ---- Pass 1: Real 3D Stylized Trees, Shrubs, Spinning Herrings, Flags & Gates ----
	{
		ScopedRenderMode rm(TUX);
		glDisable(GL_CULL_FACE);
		glEnable(GL_NORMALIZE);
		glColorMaterial(GL_FRONT_AND_BACK, GL_AMBIENT_AND_DIFFUSE);
		glEnable(GL_COLOR_MATERIAL);

		Shaders.BindProp(ctrl->viewpos, PROP_MODE_TREE, 0.028f, 0.f, (float)g_game.time);

		// 3D Trees & Shrubs
		for (std::size_t i = 0; i < Course.CollArr.size(); i++) {
			if (clip_course) {
				if (ctrl->viewpos.z - Course.CollArr[i].pt.z > fwd_clip_limit) continue;
				if (Course.CollArr[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
			}

			std::size_t tt = Course.CollArr[i].tree_type;
			const std::string& tname = (tt < Course.ObjTypes.size()) ? Course.ObjTypes[tt].name : emptyString;
			TModel3DType mtype = Models3D.ClassifyTree(tname, i);

			float treeRadius = (float)(Course.CollArr[i].diam * 0.5);
			float treeHeight = (float)Course.CollArr[i].height;
			float sway = (mtype == MODEL_SHRUB) ? 0.012f : 0.032f;
			Shaders.SetPropInstance(PROP_MODE_TREE, sway, (float)(i * 1.73), (float)g_game.time);

			glPushMatrix();
			glTranslate(Course.CollArr[i].pt);
			glRotatef((float)((i * 73) % 360), 0.f, 1.f, 0.f);
			glScalef(treeRadius, treeHeight, treeRadius);
			Models3D.Draw(mtype);
			glPopMatrix();
		}

		// 3D Items (Herrings, Slalom Flags, Start/Finish Archways)
		for (std::size_t i = 0; i < Course.NocollArr.size(); i++) {
			if (Course.NocollArr[i].collectable == 0 || Course.NocollArr[i].type.drawable == false) continue;
			if (clip_course) {
				if (ctrl->viewpos.z - Course.NocollArr[i].pt.z > fwd_clip_limit) continue;
				if (Course.NocollArr[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
			}

			TModel3DType mtype;
			if (!Models3D.ClassifyItem(Course.NocollArr[i].type.name, mtype))
				continue;

			float itemRadius = (float)(Course.NocollArr[i].diam * 0.5);
			float itemHeight = (float)Course.NocollArr[i].height;

			if (mtype == MODEL_HERRING) {
				Shaders.SetPropInstance(PROP_MODE_HERRING, 0.f, 0.f, (float)g_game.time);
			} else if (mtype == MODEL_FLAG) {
				Shaders.SetPropInstance(PROP_MODE_GATE, 0.025f, (float)(i * 2.1), (float)g_game.time);
			} else {
				Shaders.SetPropInstance(PROP_MODE_GATE, 0.f, 0.f, (float)g_game.time);
			}

			glPushMatrix();
			glTranslate(Course.NocollArr[i].pt);

			if (mtype == MODEL_HERRING) {
				float bob = 0.08f * std::sin((float)(g_game.time * 3.8 + i * 0.8));
				float spin = (float)std::fmod(g_game.time * 135.0 + i * 47.0, 360.0);
				glTranslatef(0.f, bob, 0.f);
				glRotatef(spin, 0.f, 1.f, 0.f);
				glScalef(itemRadius * 1.2f, itemHeight * 1.2f, itemRadius * 1.2f);
			} else if (mtype == MODEL_FLAG) {
				glRotatef((i % 2 == 0) ? 15.f : 165.f, 0.f, 1.f, 0.f);
				glScalef(itemRadius, itemHeight, itemRadius);
			} else if (mtype == MODEL_START_GATE || mtype == MODEL_FINISH_GATE) {
				float depthScale = std::max(0.45f, std::min(itemHeight * 0.28f, 1.2f));
				glScalef(itemRadius, itemHeight, depthScale);
			} else {
				glScalef(itemRadius, itemHeight, itemRadius);
			}

			Models3D.Draw(mtype);
			glPopMatrix();
		}

		Shaders.Unbind();
		glDisable(GL_COLOR_MATERIAL);

		// Pass 1b: Soft Golden-Cyan Ambient Glow Aura around hovering 3D Herrings
		glDisable(GL_LIGHTING);
		glDisable(GL_TEXTURE_2D);
		glEnable(GL_BLEND);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE);
		glDepthMask(GL_FALSE);

		for (std::size_t i = 0; i < Course.NocollArr.size(); i++) {
			if (Course.NocollArr[i].collectable == 0 || Course.NocollArr[i].type.drawable == false) continue;
			if (clip_course) {
				if (ctrl->viewpos.z - Course.NocollArr[i].pt.z > fwd_clip_limit) continue;
				if (Course.NocollArr[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
			}
			TModel3DType mtype;
			if (!Models3D.ClassifyItem(Course.NocollArr[i].type.name, mtype) || mtype != MODEL_HERRING)
				continue;

			float itemRadius = (float)(Course.NocollArr[i].diam * 0.5);
			float itemHeight = (float)Course.NocollArr[i].height;
			float bob = 0.08f * std::sin((float)(g_game.time * 3.8 + i * 0.8));
			float pulse = 0.92f + 0.14f * std::sin((float)(g_game.time * 4.5 + i * 1.1));
			float spin = (float)std::fmod(g_game.time * 60.0 + i * 33.0, 360.0);

			glPushMatrix();
			glTranslate(Course.NocollArr[i].pt);
			glTranslatef(0.f, bob, 0.f);
			glRotatef(spin, 0.f, 1.f, 0.f);
			glScalef(itemRadius * 1.25f * pulse, itemHeight * 1.25f * pulse, itemRadius * 1.25f * pulse);
			Models3D.Draw(MODEL_HERRING_AURA);
			glPopMatrix();
		}

		glDepthMask(GL_TRUE);
		glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);
		glEnable(GL_LIGHTING);
		glEnable(GL_CULL_FACE);
	}

	// ---- Pass 2: Fallback textured billboard for any custom non-standard course items ----
	const TObjectType* item_type = nullptr;
	bool started_fallback = false;

	for (std::size_t i = 0; i < Course.NocollArr.size(); i++) {
		if (Course.NocollArr[i].collectable == 0 || Course.NocollArr[i].type.drawable == false) continue;

		TModel3DType dummy;
		if (Models3D.ClassifyItem(Course.NocollArr[i].type.name, dummy))
			continue; // Already drawn in 3D above

		if (clip_course) {
			if (ctrl->viewpos.z - Course.NocollArr[i].pt.z > fwd_clip_limit) continue;
			if (Course.NocollArr[i].pt.z - ctrl->viewpos.z > bwd_clip_limit) continue;
		}

		if (!started_fallback) {
			PushRenderMode(TREES);
			glTexEnvf(GL_TEXTURE_ENV, GL_TEXTURE_ENV_MODE, GL_MODULATE);
			set_material(colWhite, colBlack, 1.0);
			started_fallback = true;
		}

		if (&Course.NocollArr[i].type != item_type) {
			item_type = &Course.NocollArr[i].type;
			if (item_type->texture) item_type->texture->Bind();
		}

		glPushMatrix();
		glTranslate(Course.NocollArr[i].pt);
		double itemRadius = Course.NocollArr[i].diam / 2;
		double itemHeight = Course.NocollArr[i].height;

		TVector3d normal;
		if (item_type->use_normal) {
			normal = item_type->normal;
		} else {
			normal = ctrl->viewpos - Course.NocollArr[i].pt;
			normal.Norm();
		}
		glNormal3(normal);
		normal.y = 0.0;
		normal.Norm();

		static const GLshort tex[] = {
			0, 1,
			1, 1,
			1, 0,
			0, 0,
		};

		const GLfloat vtx[] = {
			static_cast<GLfloat>(-itemRadius*normal.z),
			0.f,
			static_cast<GLfloat>(itemRadius*normal.x),

			static_cast<GLfloat>(itemRadius*normal.z),
			0.f,
			static_cast<GLfloat>(-itemRadius*normal.x),
			static_cast<GLfloat>(itemRadius*normal.z),
			static_cast<GLfloat>(itemHeight),
			static_cast<GLfloat>(-itemRadius*normal.x),
			static_cast<GLfloat>(-itemRadius*normal.z),
			static_cast<GLfloat>(itemHeight),
			static_cast<GLfloat>(itemRadius*normal.x)
		};
		glEnableClientState(GL_VERTEX_ARRAY);
		glEnableClientState(GL_TEXTURE_COORD_ARRAY);

		glVertexPointer(3, GL_FLOAT, 0, vtx);
		glTexCoordPointer(2, GL_SHORT, 0, tex);
		glDrawArrays(GL_QUADS, 0, 4);

		glDisableClientState(GL_TEXTURE_COORD_ARRAY);
		glDisableClientState(GL_VERTEX_ARRAY);
		glPopMatrix();
	}

	if (started_fallback) {
		PopRenderMode();
	}
}
