/* --------------------------------------------------------------------
EXTREME TUXRACER - Modern Stylized GLSL Shader & Post-Processing Engine

Provides cross-platform (Windows + Linux/SteamOS) OpenGL 2.0+ GLSL
shaders and FBO Bloom/Filmic Color Grading using SFML's
sf::Context::getFunction loader (zero external dependencies, automatic
fallback to fixed-function OpenGL if unavailable).
---------------------------------------------------------------------*/

#ifndef SHADERS_H
#define SHADERS_H

#include "bh.h"

enum TPropShaderMode {
	PROP_MODE_PENGUIN = 0,
	PROP_MODE_TREE    = 1,
	PROP_MODE_HERRING = 2,
	PROP_MODE_GATE    = 3
};

class CShaderManager {
private:
	bool initialized;
	bool shadersSupported;
	bool fboSupported;
	bool fboActive;

	GLuint progTerrain;
	GLuint progProp;
	GLuint progBright;
	GLuint progBlur;
	GLuint progComposite;

	// Offscreen FBOs for 3D scene + half-res ping-pong bloom
	int fboW, fboH;
	int bloomW, bloomH;
	GLuint sceneFBO;
	GLuint sceneTex;
	GLuint sceneDepthRB;
	GLuint bloomFBO[2];
	GLuint bloomTex[2];

	// Current lighting mood uniforms (synced to g_game.light_id)
	float sunDir[3];
	float sunColor[3];
	float skyColor[3];
	float groundColor[3];
	float rimColor[3];
	float fogColor[3];
	float fogStart;
	float fogEnd;

	bool LoadGLFunctions();
	GLuint CompileShader(GLenum type, const char* src, const char* label);
	GLuint LinkProgram(const char* vsrc, const char* fsrc, const char* label);
	void DestroyFBOs();
	bool EnsureFBOs(int width, int height);
	void DrawFullscreenQuad();

public:
	CShaderManager();
	~CShaderManager();

	void Init();
	void Shutdown();

	bool HasShaders() const { return shadersSupported; }
	bool HasPostProcess() const { return shadersSupported && fboSupported; }

	// Call once per frame before rendering 3D world to sync sun/sky/fog palette
	void UpdateLightMood(std::size_t light_id, float fog_start, float fog_end, const float* env_fog_col);

	// 3D Post-Processing FBO frame brackets
	void BeginSceneFBO(int width, int height);
	void EndSceneFBOAndComposite(int width, int height, float time_sec);

	// Terrain shader (snow micro-sparkle, glossy ice Fresnel, hemisphere bounce, atmospheric haze)
	void BindTerrain(const TVector3d& camPos, bool isShiny, bool useAlphaMask);
	void SetTerrainShiny(bool isShiny);

	// Stylized character & 3D prop shader (Half-Lambert, rim light, wind sway, bloom-ready emissives)
	void BindProp(const TVector3d& camPos, TPropShaderMode mode, float swayAmt = 0.f, float objSeed = 0.f, float timeSec = 0.f);
	void SetPropInstance(TPropShaderMode mode, float swayAmt, float objSeed, float timeSec);

	// Unbind back to fixed-function / SFML
	void Unbind();
};

extern CShaderManager Shaders;

#endif
