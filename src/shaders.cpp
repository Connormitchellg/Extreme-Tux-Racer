/* --------------------------------------------------------------------
EXTREME TUXRACER - Modern Stylized GLSL Shader & Post-Processing Engine
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "shaders.h"
#include "ogl.h"
#include "spx.h"
#include <SFML/Window/Context.hpp>
#include <cmath>
#include <cstring>
#include <algorithm>

CShaderManager Shaders;

// ---- Self-contained OpenGL 2.0 / FBO constants & function typedefs ----
#ifndef GL_FRAGMENT_SHADER
#define GL_FRAGMENT_SHADER                0x8B30
#endif
#ifndef GL_VERTEX_SHADER
#define GL_VERTEX_SHADER                  0x8B31
#endif
#ifndef GL_COMPILE_STATUS
#define GL_COMPILE_STATUS                 0x8B81
#endif
#ifndef GL_LINK_STATUS
#define GL_LINK_STATUS                    0x8B82
#endif
#ifndef GL_INFO_LOG_LENGTH
#define GL_INFO_LOG_LENGTH                0x8B84
#endif
#ifndef GL_TEXTURE0
#define GL_TEXTURE0                       0x84C0
#endif
#ifndef GL_TEXTURE1
#define GL_TEXTURE1                       0x84C1
#endif
#ifndef GL_CLAMP_TO_EDGE
#define GL_CLAMP_TO_EDGE                  0x812F
#endif
#ifndef GL_FRAMEBUFFER
#define GL_FRAMEBUFFER                    0x8D40
#endif
#ifndef GL_RENDERBUFFER
#define GL_RENDERBUFFER                   0x8D41
#endif
#ifndef GL_COLOR_ATTACHMENT0
#define GL_COLOR_ATTACHMENT0              0x8CE0
#endif
#ifndef GL_DEPTH_ATTACHMENT
#define GL_DEPTH_ATTACHMENT               0x8D00
#endif
#ifndef GL_DEPTH_COMPONENT24
#define GL_DEPTH_COMPONENT24              0x81A6
#endif
#ifndef GL_FRAMEBUFFER_COMPLETE
#define GL_FRAMEBUFFER_COMPLETE           0x8CD5
#endif

#ifdef _WIN32
#define ETR_APIENTRY __stdcall
#else
#define ETR_APIENTRY
#endif

typedef GLuint (ETR_APIENTRY *PFN_glCreateShader)(GLenum);
typedef void   (ETR_APIENTRY *PFN_glShaderSource)(GLuint, GLsizei, const char**, const GLint*);
typedef void   (ETR_APIENTRY *PFN_glCompileShader)(GLuint);
typedef void   (ETR_APIENTRY *PFN_glGetShaderiv)(GLuint, GLenum, GLint*);
typedef void   (ETR_APIENTRY *PFN_glGetShaderInfoLog)(GLuint, GLsizei, GLsizei*, char*);
typedef void   (ETR_APIENTRY *PFN_glDeleteShader)(GLuint);
typedef GLuint (ETR_APIENTRY *PFN_glCreateProgram)(void);
typedef void   (ETR_APIENTRY *PFN_glAttachShader)(GLuint, GLuint);
typedef void   (ETR_APIENTRY *PFN_glLinkProgram)(GLuint);
typedef void   (ETR_APIENTRY *PFN_glGetProgramiv)(GLuint, GLenum, GLint*);
typedef void   (ETR_APIENTRY *PFN_glGetProgramInfoLog)(GLuint, GLsizei, GLsizei*, char*);
typedef void   (ETR_APIENTRY *PFN_glUseProgram)(GLuint);
typedef void   (ETR_APIENTRY *PFN_glDeleteProgram)(GLuint);
typedef GLint  (ETR_APIENTRY *PFN_glGetUniformLocation)(GLuint, const char*);
typedef void   (ETR_APIENTRY *PFN_glUniform1i)(GLint, GLint);
typedef void   (ETR_APIENTRY *PFN_glUniform1f)(GLint, GLfloat);
typedef void   (ETR_APIENTRY *PFN_glUniform2f)(GLint, GLfloat, GLfloat);
typedef void   (ETR_APIENTRY *PFN_glUniform3f)(GLint, GLfloat, GLfloat, GLfloat);
typedef void   (ETR_APIENTRY *PFN_glActiveTexture)(GLenum);

typedef void   (ETR_APIENTRY *PFN_glGenFramebuffers)(GLsizei, GLuint*);
typedef void   (ETR_APIENTRY *PFN_glBindFramebuffer)(GLenum, GLuint);
typedef void   (ETR_APIENTRY *PFN_glDeleteFramebuffers)(GLsizei, const GLuint*);
typedef void   (ETR_APIENTRY *PFN_glFramebufferTexture2D)(GLenum, GLenum, GLenum, GLuint, GLint);
typedef void   (ETR_APIENTRY *PFN_glGenRenderbuffers)(GLsizei, GLuint*);
typedef void   (ETR_APIENTRY *PFN_glBindRenderbuffer)(GLenum, GLuint);
typedef void   (ETR_APIENTRY *PFN_glDeleteRenderbuffers)(GLsizei, const GLuint*);
typedef void   (ETR_APIENTRY *PFN_glRenderbufferStorage)(GLenum, GLenum, GLsizei, GLsizei);
typedef void   (ETR_APIENTRY *PFN_glFramebufferRenderbuffer)(GLenum, GLenum, GLenum, GLuint);
typedef GLenum (ETR_APIENTRY *PFN_glCheckFramebufferStatus)(GLenum);

static PFN_glCreateShader            p_glCreateShader = nullptr;
static PFN_glShaderSource            p_glShaderSource = nullptr;
static PFN_glCompileShader           p_glCompileShader = nullptr;
static PFN_glGetShaderiv             p_glGetShaderiv = nullptr;
static PFN_glGetShaderInfoLog        p_glGetShaderInfoLog = nullptr;
static PFN_glDeleteShader            p_glDeleteShader = nullptr;
static PFN_glCreateProgram           p_glCreateProgram = nullptr;
static PFN_glAttachShader            p_glAttachShader = nullptr;
static PFN_glLinkProgram             p_glLinkProgram = nullptr;
static PFN_glGetProgramiv            p_glGetProgramiv = nullptr;
static PFN_glGetProgramInfoLog       p_glGetProgramInfoLog = nullptr;
static PFN_glUseProgram              p_glUseProgram = nullptr;
static PFN_glDeleteProgram           p_glDeleteProgram = nullptr;
static PFN_glGetUniformLocation      p_glGetUniformLocation = nullptr;
static PFN_glUniform1i               p_glUniform1i = nullptr;
static PFN_glUniform1f               p_glUniform1f = nullptr;
static PFN_glUniform2f               p_glUniform2f = nullptr;
static PFN_glUniform3f               p_glUniform3f = nullptr;
static PFN_glActiveTexture           p_glActiveTexture = nullptr;

static PFN_glGenFramebuffers         p_glGenFramebuffers = nullptr;
static PFN_glBindFramebuffer         p_glBindFramebuffer = nullptr;
static PFN_glDeleteFramebuffers      p_glDeleteFramebuffers = nullptr;
static PFN_glFramebufferTexture2D    p_glFramebufferTexture2D = nullptr;
static PFN_glGenRenderbuffers        p_glGenRenderbuffers = nullptr;
static PFN_glBindRenderbuffer        p_glBindRenderbuffer = nullptr;
static PFN_glDeleteRenderbuffers     p_glDeleteRenderbuffers = nullptr;
static PFN_glRenderbufferStorage     p_glRenderbufferStorage = nullptr;
static PFN_glFramebufferRenderbuffer p_glFramebufferRenderbuffer = nullptr;
static PFN_glCheckFramebufferStatus  p_glCheckFramebufferStatus = nullptr;

// ====================================================================
//  GLSL 1.20 SHADERS — Stylized Alpine Lighting + Snow Sparkle + Bloom
// ====================================================================

// ---- 1. Terrain Shader (Snow Micro-Sparkle, Glossy Ice, Hemisphere Bounce) ----
static const char* kTerrainVert = R"GLSL(
#version 120
varying vec3 vWorldPos;
varying vec3 vNormal;
varying vec2 vTexCoord;
varying vec4 vVertColor;
varying float vEyeDist;

void main() {
	vWorldPos = gl_Vertex.xyz;
	vNormal = normalize(gl_Normal);
	vTexCoord = vec2(gl_Vertex.x / 6.0, gl_Vertex.z / 6.0);
	vVertColor = gl_Color;
	vec4 eyePos = gl_ModelViewMatrix * gl_Vertex;
	vEyeDist = length(eyePos.xyz);
	gl_Position = gl_ProjectionMatrix * eyePos;
}
)GLSL";

static const char* kTerrainFrag = R"GLSL(
#version 120
uniform sampler2D uTex;
uniform vec3 uCamPos;
uniform vec3 uSunDir;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uGroundColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform float uIsShiny;

varying vec3 vWorldPos;
varying vec3 vNormal;
varying vec2 vTexCoord;
varying vec4 vVertColor;
varying float vEyeDist;

float hash21(vec2 p) {
	p = fract(p * vec2(123.34, 456.21));
	p += dot(p, p + 45.32);
	return fract(p.x * p.y);
}

void main() {
	vec4 texCol = texture2D(uTex, vTexCoord);
	vec3 N = normalize(vNormal);
	vec3 V = normalize(uCamPos - vWorldPos);
	vec3 L = normalize(uSunDir);

	// Stylized Half-Lambert wrap lighting so snowy slopes feel velvety & colorful
	float NdotL = dot(N, L);
	float wrapDiff = pow(clamp(NdotL * 0.5 + 0.5, 0.0, 1.0), 1.35);

	// Hemisphere sky + bounced alpine snow fill (cool azure shadows, comfortable non-blinding snow)
	float hemi = N.y * 0.5 + 0.5;
	vec3 ambient = mix(uGroundColor, uSkyColor, hemi) * 0.56;

	vec3 lit = texCol.rgb * (ambient + uSunColor * wrapDiff * 0.58);

	// Subtle procedural micro-grain detail so close-up terrain feels crisp
	float grain = (sin(vWorldPos.x * 3.7) * cos(vWorldPos.z * 3.7)) * 0.028;
	lit *= (1.0 + grain);

	// View-dependent snow crystal micro-sparkle & ice Fresnel reflection
	vec3 H = normalize(L + V);
	float NdotH = max(dot(N, H), 0.0);
	float fresnel = pow(1.0 - max(dot(N, V), 0.0), 3.0);

	float lum = dot(texCol.rgb, vec3(0.299, 0.587, 0.114));
	if (uIsShiny > 0.5) {
		// Slick glossy frozen ice: vibrant sky reflection + tight sun specular
		lit = mix(lit, uSkyColor * 1.12, fresnel * 0.48);
		lit += uSunColor * pow(NdotH, 42.0) * 0.62;
	} else if (lum > 0.65) {
		// Powdery snow: gentle sculpted sheen + delicate twinkling diamond sun glints
		lit += uSkyColor * fresnel * 0.08;
		float specBroad = pow(NdotH, 12.0) * 0.07;
		lit += uSunColor * specBroad;

		vec2 cell = floor(vWorldPos.xz * 7.5);
		float h = hash21(cell);
		float viewSpark = sin(h * 62.83 + dot(V.xz, vec2(17.0, 23.0)));
		float sparkle = step(0.968, h) * smoothstep(0.60, 0.98, viewSpark)
		              * smoothstep(38.0, 3.0, vEyeDist) * max(0.2, NdotL + 0.4);
		lit += uSunColor * sparkle * 0.55;
	}

	// Atmospheric distance perspective blending cleanly into sky horizon
	float fogFactor = smoothstep(uFogStart, uFogEnd, vEyeDist);
	// Slight warm sun-scatter glow in distance haze
	float sunView = pow(max(dot(-V, L), 0.0), 4.0);
	vec3 hazeCol = uFogColor + uSunColor * sunView * 0.12;
	vec3 finalRgb = mix(lit, hazeCol, fogFactor * 0.90);

	// Preserve ETR quadtree multi-pass vertex color & blend alpha exactly
	gl_FragColor = vec4(finalRgb * vVertColor.rgb, vVertColor.a);
}
)GLSL";

// ---- 2. Stylized Penguins & 3D World Props Shader (Rim Light + Wind Sway + Glow) ----
static const char* kPropVert = R"GLSL(
#version 120
uniform float uSwayAmt;
uniform float uObjSeed;
uniform float uTime;

varying vec3 vNormalEye;
varying vec3 vEyePos;
varying vec4 vBaseColor;
varying float vLocalY;
varying float vEyeDist;

void main() {
	vec4 pos = gl_Vertex;
	vLocalY = pos.y;

	// Gentle living wind sway on tree foliage & flags
	if (uSwayAmt > 0.0001 && pos.y > 0.12) {
		float bend = (pos.y - 0.12) * (pos.y - 0.12);
		float gust = sin(uTime * 1.85 + uObjSeed) + 0.35 * sin(uTime * 3.4 + uObjSeed * 1.7);
		pos.x += gust * uSwayAmt * bend;
		pos.z += cos(uTime * 1.45 + uObjSeed * 1.3) * uSwayAmt * 0.65 * bend;
	}

	vec4 eyePos = gl_ModelViewMatrix * pos;
	vEyePos = eyePos.xyz;
	vEyeDist = length(eyePos.xyz);
	vNormalEye = normalize(gl_NormalMatrix * gl_Normal);
	vBaseColor = gl_Color;
	gl_Position = gl_ProjectionMatrix * eyePos;
}
)GLSL";

static const char* kPropFrag = R"GLSL(
#version 120
uniform vec3 uSunDirEye;
uniform vec3 uUpEye;
uniform vec3 uSunColor;
uniform vec3 uSkyColor;
uniform vec3 uGroundColor;
uniform vec3 uRimColor;
uniform vec3 uFogColor;
uniform float uFogStart;
uniform float uFogEnd;
uniform int uPropMode; // 0=Penguin, 1=Tree, 2=Herring, 3=Gate/Flag

varying vec3 vNormalEye;
varying vec3 vEyePos;
varying vec4 vBaseColor;
varying float vLocalY;
varying float vEyeDist;

void main() {
	vec3 N = normalize(vNormalEye);
	if (!gl_FrontFacing) N = -N;
	vec3 V = normalize(-vEyePos);
	vec3 L = normalize(uSunDirEye);
	vec3 U = normalize(uUpEye);

	// Smooth Half-Lambert stylized wrap lighting (Team Sonic Racing / Nintendo style)
	float NdotL = dot(N, L);
	float wrapDiff = pow(clamp(NdotL * 0.5 + 0.5, 0.0, 1.0), 1.30);

	// Hemisphere ambient: sky cyan from above, cool bounced snow from below
	float hemi = dot(N, U) * 0.5 + 0.5;
	vec3 ambient = mix(uGroundColor, uSkyColor, hemi) * 0.72;

	vec3 baseCol = vBaseColor.rgb;
	vec3 H = normalize(L + V);
	float NdotH = max(dot(N, H), 0.0);
	float fresnel = pow(1.0 - max(dot(N, V), 0.0), 2.75);

	vec3 lit = baseCol * (ambient + uSunColor * wrapDiff * 0.78);

	if (uPropMode == 0) {
		// PENGUINS: silky satin sheen + strong cohesive sky/sun Fresnel rim light
		float spec = pow(NdotH, 24.0) * 0.34;
		float rimMask = smoothstep(0.15, 0.85, hemi + 0.25);
		lit += uSunColor * spec;
		lit += uRimColor * fresnel * 0.50 * rimMask;
		// Soft atmospheric edge wrap so penguins blend naturally into snowy air
		lit = mix(lit, uFogColor * 1.05, fresnel * 0.14);
	} else if (uPropMode == 1) {
		// 3D TREES & SHRUBS: soft vertical AO + sunlit tips + ground-base snow melt + glowing lights!
		float ao = mix(0.74, 1.08, clamp(vLocalY * 1.15, 0.0, 1.0));
		lit *= ao;
		lit += uRimColor * fresnel * 0.30 * clamp(hemi + 0.2, 0.0, 1.0);

		// Soft atmospheric silhouette wrap (melts harsh dark pine edges into alpine light)
		lit = mix(lit, uFogColor * 1.04, fresnel * 0.18);

		// Gentle snow-bounce wrap right at ground contact so trunks melt smoothly into the slope
		float groundBlend = 1.0 - smoothstep(0.0, 0.09, vLocalY);
		lit = mix(lit, uSkyColor * 0.65 + uGroundColor * 0.55, groundBlend * 0.28);

		// Detect vibrant saturated holiday ornaments / fairy lights / gold star toppers
		// so they emit a cozy festive glow that catches the bloom shader!
		float maxC = max(baseCol.r, max(baseCol.g, baseCol.b));
		float minC = min(baseCol.r, min(baseCol.g, baseCol.b));
		float sat = (maxC > 0.01) ? ((maxC - minC) / maxC) : 0.0;
		float isWarmOrnament = step(0.78, baseCol.r) * step(0.45, sat);
		if (isWarmOrnament > 0.5) {
			lit += baseCol * 0.72;
		}
	} else if (uPropMode == 2) {
		// SCULPTED 3D HERRING: iridescent satin-metallic scales & gleaming golden fins
		// Keep dark glossy pupils crisp while metallic scales & gold fins shimmer!
		float baseLum = dot(baseCol, vec3(0.299, 0.587, 0.114));
		float spec = pow(NdotH, 32.0) * 0.90;
		lit = mix(lit, uSkyColor * 1.18, fresnel * 0.36 * smoothstep(0.08, 0.35, baseLum));
		lit += uSunColor * spec + baseCol * (0.20 * smoothstep(0.15, 0.65, baseLum));
	} else {
		// GATES & FLAGS: crisp painted sheen + subtle rim wrap + snow-base ground blend
		float spec = pow(NdotH, 18.0) * 0.24;
		lit += uSunColor * spec + uRimColor * fresnel * 0.28;
		lit = mix(lit, uFogColor * 1.04, fresnel * 0.14);
	}

	// Atmospheric haze matched to terrain so distant trees melt naturally into the horizon
	float fogFactor = smoothstep(uFogStart, uFogEnd, vEyeDist);
	vec3 finalRgb = mix(lit, uFogColor, fogFactor * 0.90);

	gl_FragColor = vec4(finalRgb, vBaseColor.a);
}
)GLSL";

// ---- 3. Post-Processing Pass A: Soft-Knee Bright Extract ----
static const char* kPostVert = R"GLSL(
#version 120
varying vec2 vUV;
void main() {
	vUV = gl_MultiTexCoord0.xy;
	gl_Position = gl_Vertex;
}
)GLSL";

static const char* kBrightFrag = R"GLSL(
#version 120
uniform sampler2D uScene;
varying vec2 vUV;

void main() {
	vec3 col = texture2D(uScene, vUV).rgb;
	float luma = dot(col, vec3(0.2126, 0.7152, 0.0722));
	// Selective soft-knee bloom above 0.92 so sun, golden fish & fairy lights glow
	// without turning regular snowy slopes into blinding white glare!
	float contrib = smoothstep(0.92, 1.32, luma);
	gl_FragColor = vec4(col * contrib, 1.0);
}
)GLSL";

// ---- 4. Post-Processing Pass B: 9-Tap Separable Gaussian Blur ----
static const char* kBlurFrag = R"GLSL(
#version 120
uniform sampler2D uTex;
uniform vec2 uTexelStep;
varying vec2 vUV;

void main() {
	vec3 sum = texture2D(uTex, vUV).rgb * 0.227027;
	sum += texture2D(uTex, vUV + uTexelStep * 1.384615).rgb * 0.316216;
	sum += texture2D(uTex, vUV - uTexelStep * 1.384615).rgb * 0.316216;
	sum += texture2D(uTex, vUV + uTexelStep * 3.230769).rgb * 0.070270;
	sum += texture2D(uTex, vUV - uTexelStep * 3.230769).rgb * 0.070270;
	gl_FragColor = vec4(sum, 1.0);
}
)GLSL";

// ---- 5. Post-Processing Pass C: FXAA + Bloom + ACES Filmic Tone Map + Alpine Color Grade ----
static const char* kCompositeFrag = R"GLSL(
#version 120
uniform sampler2D uScene;
uniform sampler2D uBloom;
uniform vec2 uTexelSize;
varying vec2 vUV;

float lumaOf(vec3 c) {
	return dot(c, vec3(0.299, 0.587, 0.114));
}

// Fast Approximate Anti-Aliasing (FXAA) to eliminate 3D diagonal stair-stepping in FBO
vec3 sampleFXAA(sampler2D tex, vec2 uv, vec2 px) {
	vec3 rgbM  = texture2D(tex, uv).rgb;
	vec3 rgbNW = texture2D(tex, uv + vec2(-px.x, -px.y)).rgb;
	vec3 rgbNE = texture2D(tex, uv + vec2( px.x, -px.y)).rgb;
	vec3 rgbSW = texture2D(tex, uv + vec2(-px.x,  px.y)).rgb;
	vec3 rgbSE = texture2D(tex, uv + vec2( px.x,  px.y)).rgb;

	float lumaM  = lumaOf(rgbM);
	float lumaNW = lumaOf(rgbNW);
	float lumaNE = lumaOf(rgbNE);
	float lumaSW = lumaOf(rgbSW);
	float lumaSE = lumaOf(rgbSE);

	float lumaMin = min(lumaM, min(min(lumaNW, lumaNE), min(lumaSW, lumaSE)));
	float lumaMax = max(lumaM, max(max(lumaNW, lumaNE), max(lumaSW, lumaSE)));
	float contrast = lumaMax - lumaMin;
	if (contrast < max(0.022, lumaMax * 0.06)) return rgbM;

	vec2 dir;
	dir.x = -((lumaNW + lumaNE) - (lumaSW + lumaSE));
	dir.y =  ((lumaNW + lumaSW) - (lumaNE + lumaSE));

	float dirReduce = max((lumaNW + lumaNE + lumaSW + lumaSE) * 0.03125, 0.0078125);
	float rcpDirMin = 1.0 / (min(abs(dir.x), abs(dir.y)) + dirReduce);
	dir = clamp(dir * rcpDirMin, vec2(-8.0), vec2(8.0)) * px;

	vec3 rgbA = 0.5 * (
		texture2D(tex, uv + dir * (1.0 / 3.0 - 0.5)).rgb +
		texture2D(tex, uv + dir * (2.0 / 3.0 - 0.5)).rgb);
	vec3 rgbB = rgbA * 0.5 + 0.25 * (
		texture2D(tex, uv + dir * -0.5).rgb +
		texture2D(tex, uv + dir *  0.5).rgb);

	float lumaB = lumaOf(rgbB);
	vec3 fxaaCol = (lumaB < lumaMin || lumaB > lumaMax) ? rgbA : rgbB;

	// Gentle sub-pixel smoothing along high-contrast diagonal borders
	vec3 avgNeighbors = 0.25 * (rgbNW + rgbNE + rgbSW + rgbSE);
	float subBlend = clamp(abs(lumaM - lumaOf(avgNeighbors)) / max(contrast, 0.001), 0.0, 1.0);
	return mix(fxaaCol, avgNeighbors, subBlend * subBlend * 0.28);
}

vec3 acesToneMap(vec3 x) {
	const float a = 2.51;
	const float b = 0.03;
	const float c = 2.43;
	const float d = 0.59;
	const float e = 0.14;
	return clamp((x * (a * x + b)) / (x * (c * x + d) + e), 0.0, 1.0);
}

void main() {
	vec3 scene = sampleFXAA(uScene, vUV, uTexelSize);
	vec3 bloom = texture2D(uBloom, vUV).rgb;

	// Combine crisp FXAA-smoothed scene + balanced selective bloom (comfortable on eyes!)
	vec3 col = scene + bloom * 0.32;

	// Balanced exposure + ACES-inspired filmic curve (preserves sculpted snow drifts & tracks)
	vec3 filmed = acesToneMap(col * 0.98);
	col = mix(clamp(col, 0.0, 1.0), filmed, 0.58);

	// Cohesive alpine color grade: subtle cool shadow tint, warm sunlit highlights, +12% vibrancy
	float luma = lumaOf(col);
	col = mix(vec3(luma), col, 1.13);
	vec3 shadowTint = vec3(0.95, 0.99, 1.06);
	vec3 hiTint     = vec3(1.03, 1.01, 0.97);
	col *= mix(shadowTint, hiTint, smoothstep(0.2, 0.85, luma));

	// Subtle cinematic edge vignette (keeps center bright and focused)
	vec2 vigUV = vUV * 2.0 - 1.0;
	float vig = 1.0 - dot(vigUV * vec2(0.55, 0.65), vigUV * vec2(0.55, 0.65)) * 0.24;
	col *= clamp(vig, 0.82, 1.0);

	gl_FragColor = vec4(clamp(col, 0.0, 1.0), 1.0);
}
)GLSL";

// ====================================================================
//  Implementation
// ====================================================================

CShaderManager::CShaderManager() :
	initialized(false),
	shadersSupported(false),
	fboSupported(false),
	fboActive(false),
	progTerrain(0),
	progProp(0),
	progBright(0),
	progBlur(0),
	progComposite(0),
	fboW(0), fboH(0),
	bloomW(0), bloomH(0),
	sceneFBO(0), sceneTex(0), sceneDepthRB(0),
	fogStart(30.f), fogEnd(125.f) {
	bloomFBO[0] = bloomFBO[1] = 0;
	bloomTex[0] = bloomTex[1] = 0;
	sunDir[0] = 0.45f; sunDir[1] = 0.75f; sunDir[2] = 0.48f;
	sunColor[0] = 1.1f; sunColor[1] = 1.05f; sunColor[2] = 0.94f;
	skyColor[0] = 0.58f; skyColor[1] = 0.80f; skyColor[2] = 1.05f;
	groundColor[0] = 0.48f; groundColor[1] = 0.62f; groundColor[2] = 0.86f;
	rimColor[0] = 0.85f; rimColor[1] = 0.95f; rimColor[2] = 1.15f;
	fogColor[0] = 0.74f; fogColor[1] = 0.86f; fogColor[2] = 0.98f;
}

CShaderManager::~CShaderManager() {
	Shutdown();
}

static sf::GlFunctionPointer GetGLProc(const char* name, const char* fallback = nullptr) {
	sf::GlFunctionPointer fn = sf::Context::getFunction(name);
	if (!fn && fallback) fn = sf::Context::getFunction(fallback);
	return fn;
}

bool CShaderManager::LoadGLFunctions() {
	p_glCreateShader        = (PFN_glCreateShader)GetGLProc("glCreateShader");
	p_glShaderSource        = (PFN_glShaderSource)GetGLProc("glShaderSource");
	p_glCompileShader       = (PFN_glCompileShader)GetGLProc("glCompileShader");
	p_glGetShaderiv         = (PFN_glGetShaderiv)GetGLProc("glGetShaderiv");
	p_glGetShaderInfoLog    = (PFN_glGetShaderInfoLog)GetGLProc("glGetShaderInfoLog");
	p_glDeleteShader        = (PFN_glDeleteShader)GetGLProc("glDeleteShader");
	p_glCreateProgram       = (PFN_glCreateProgram)GetGLProc("glCreateProgram");
	p_glAttachShader        = (PFN_glAttachShader)GetGLProc("glAttachShader");
	p_glLinkProgram         = (PFN_glLinkProgram)GetGLProc("glLinkProgram");
	p_glGetProgramiv        = (PFN_glGetProgramiv)GetGLProc("glGetProgramiv");
	p_glGetProgramInfoLog   = (PFN_glGetProgramInfoLog)GetGLProc("glGetProgramInfoLog");
	p_glUseProgram          = (PFN_glUseProgram)GetGLProc("glUseProgram");
	p_glDeleteProgram       = (PFN_glDeleteProgram)GetGLProc("glDeleteProgram");
	p_glGetUniformLocation  = (PFN_glGetUniformLocation)GetGLProc("glGetUniformLocation");
	p_glUniform1i           = (PFN_glUniform1i)GetGLProc("glUniform1i");
	p_glUniform1f           = (PFN_glUniform1f)GetGLProc("glUniform1f");
	p_glUniform2f           = (PFN_glUniform2f)GetGLProc("glUniform2f");
	p_glUniform3f           = (PFN_glUniform3f)GetGLProc("glUniform3f");
	p_glActiveTexture       = (PFN_glActiveTexture)GetGLProc("glActiveTexture", "glActiveTextureARB");

	bool shOk = p_glCreateShader && p_glShaderSource && p_glCompileShader &&
	            p_glGetShaderiv && p_glGetShaderInfoLog && p_glDeleteShader &&
	            p_glCreateProgram && p_glAttachShader && p_glLinkProgram &&
	            p_glGetProgramiv && p_glGetProgramInfoLog && p_glUseProgram &&
	            p_glDeleteProgram && p_glGetUniformLocation && p_glUniform1i &&
	            p_glUniform1f && p_glUniform2f && p_glUniform3f && p_glActiveTexture;

	p_glGenFramebuffers         = (PFN_glGenFramebuffers)GetGLProc("glGenFramebuffers", "glGenFramebuffersEXT");
	p_glBindFramebuffer         = (PFN_glBindFramebuffer)GetGLProc("glBindFramebuffer", "glBindFramebufferEXT");
	p_glDeleteFramebuffers      = (PFN_glDeleteFramebuffers)GetGLProc("glDeleteFramebuffers", "glDeleteFramebuffersEXT");
	p_glFramebufferTexture2D    = (PFN_glFramebufferTexture2D)GetGLProc("glFramebufferTexture2D", "glFramebufferTexture2DEXT");
	p_glGenRenderbuffers        = (PFN_glGenRenderbuffers)GetGLProc("glGenRenderbuffers", "glGenRenderbuffersEXT");
	p_glBindRenderbuffer        = (PFN_glBindRenderbuffer)GetGLProc("glBindRenderbuffer", "glBindRenderbufferEXT");
	p_glDeleteRenderbuffers     = (PFN_glDeleteRenderbuffers)GetGLProc("glDeleteRenderbuffers", "glDeleteRenderbuffersEXT");
	p_glRenderbufferStorage     = (PFN_glRenderbufferStorage)GetGLProc("glRenderbufferStorage", "glRenderbufferStorageEXT");
	p_glFramebufferRenderbuffer = (PFN_glFramebufferRenderbuffer)GetGLProc("glFramebufferRenderbuffer", "glFramebufferRenderbufferEXT");
	p_glCheckFramebufferStatus  = (PFN_glCheckFramebufferStatus)GetGLProc("glCheckFramebufferStatus", "glCheckFramebufferStatusEXT");

	fboSupported = shOk && p_glGenFramebuffers && p_glBindFramebuffer && p_glDeleteFramebuffers &&
	               p_glFramebufferTexture2D && p_glGenRenderbuffers && p_glBindRenderbuffer &&
	               p_glDeleteRenderbuffers && p_glRenderbufferStorage && p_glFramebufferRenderbuffer &&
	               p_glCheckFramebufferStatus;

	return shOk;
}

GLuint CShaderManager::CompileShader(GLenum type, const char* src, const char* label) {
	GLuint sh = p_glCreateShader(type);
	p_glShaderSource(sh, 1, &src, nullptr);
	p_glCompileShader(sh);
	GLint ok = 0;
	p_glGetShaderiv(sh, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		char log[1024];
		GLsizei len = 0;
		p_glGetShaderInfoLog(sh, sizeof(log) - 1, &len, log);
		log[len] = '\0';
		Message("GLSL compile error in ", std::string(label) + ": " + log);
		p_glDeleteShader(sh);
		return 0;
	}
	return sh;
}

GLuint CShaderManager::LinkProgram(const char* vsrc, const char* fsrc, const char* label) {
	GLuint vs = CompileShader(GL_VERTEX_SHADER, vsrc, label);
	if (!vs) return 0;
	GLuint fs = CompileShader(GL_FRAGMENT_SHADER, fsrc, label);
	if (!fs) {
		p_glDeleteShader(vs);
		return 0;
	}
	GLuint prog = p_glCreateProgram();
	p_glAttachShader(prog, vs);
	p_glAttachShader(prog, fs);
	p_glLinkProgram(prog);
	p_glDeleteShader(vs);
	p_glDeleteShader(fs);

	GLint ok = 0;
	p_glGetProgramiv(prog, GL_LINK_STATUS, &ok);
	if (!ok) {
		char log[1024];
		GLsizei len = 0;
		p_glGetProgramInfoLog(prog, sizeof(log) - 1, &len, log);
		log[len] = '\0';
		Message("GLSL link error in ", std::string(label) + ": " + log);
		p_glDeleteProgram(prog);
		return 0;
	}
	return prog;
}

void CShaderManager::Init() {
	if (initialized) return;
	initialized = true;

	if (!LoadGLFunctions()) {
		Message("GLSL shaders not available; falling back to classic OpenGL.");
		shadersSupported = false;
		fboSupported = false;
		return;
	}

	progTerrain   = LinkProgram(kTerrainVert, kTerrainFrag, "terrain");
	progProp      = LinkProgram(kPropVert, kPropFrag, "prop");
	progBright    = LinkProgram(kPostVert, kBrightFrag, "bright");
	progBlur      = LinkProgram(kPostVert, kBlurFrag, "blur");
	progComposite = LinkProgram(kPostVert, kCompositeFrag, "composite");

	shadersSupported = (progTerrain != 0 && progProp != 0);
	if (!progBright || !progBlur || !progComposite) {
		fboSupported = false;
	}

	if (shadersSupported) {
		Message("Modern Stylized GLSL Shaders initialized!", fboSupported ? " (with Bloom + Filmic Post-Processing)" : " (no FBO)");
	}
}

void CShaderManager::DestroyFBOs() {
	if (!fboSupported) return;
	if (sceneFBO) { p_glDeleteFramebuffers(1, &sceneFBO); sceneFBO = 0; }
	if (sceneTex) { glDeleteTextures(1, &sceneTex); sceneTex = 0; }
	if (sceneDepthRB) { p_glDeleteRenderbuffers(1, &sceneDepthRB); sceneDepthRB = 0; }
	for (int i = 0; i < 2; i++) {
		if (bloomFBO[i]) { p_glDeleteFramebuffers(1, &bloomFBO[i]); bloomFBO[i] = 0; }
		if (bloomTex[i]) { glDeleteTextures(1, &bloomTex[i]); bloomTex[i] = 0; }
	}
	fboW = fboH = bloomW = bloomH = 0;
}

void CShaderManager::Shutdown() {
	DestroyFBOs();
	if (p_glDeleteProgram) {
		if (progTerrain)   { p_glDeleteProgram(progTerrain);   progTerrain = 0; }
		if (progProp)      { p_glDeleteProgram(progProp);      progProp = 0; }
		if (progBright)    { p_glDeleteProgram(progBright);    progBright = 0; }
		if (progBlur)      { p_glDeleteProgram(progBlur);      progBlur = 0; }
		if (progComposite) { p_glDeleteProgram(progComposite); progComposite = 0; }
	}
	shadersSupported = false;
	fboSupported = false;
	initialized = false;
}

static void SetupColorTex(GLuint& tex, int w, int h) {
	glGenTextures(1, &tex);
	glBindTexture(GL_TEXTURE_2D, tex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
}

bool CShaderManager::EnsureFBOs(int width, int height) {
	if (!fboSupported || width <= 0 || height <= 0) return false;
	if (sceneFBO != 0 && fboW == width && fboH == height) return true;

	DestroyFBOs();
	fboW = width;
	fboH = height;
	bloomW = std::max(64, width / 2);
	bloomH = std::max(64, height / 2);

	// 1. Main full-res 3D Scene FBO with 24-bit depth buffer
	p_glGenFramebuffers(1, &sceneFBO);
	p_glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
	SetupColorTex(sceneTex, fboW, fboH);
	p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);

	p_glGenRenderbuffers(1, &sceneDepthRB);
	p_glBindRenderbuffer(GL_RENDERBUFFER, sceneDepthRB);
	p_glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, fboW, fboH);
	p_glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepthRB);

	if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
		Message("Scene FBO incomplete; disabling post-processing.");
		p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
		DestroyFBOs();
		fboSupported = false;
		return false;
	}

	// 2. Two half-res ping-pong Bloom FBOs
	for (int i = 0; i < 2; i++) {
		p_glGenFramebuffers(1, &bloomFBO[i]);
		p_glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[i]);
		SetupColorTex(bloomTex[i], bloomW, bloomH);
		p_glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, bloomTex[i], 0);
		if (p_glCheckFramebufferStatus(GL_FRAMEBUFFER) != GL_FRAMEBUFFER_COMPLETE) {
			p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
			DestroyFBOs();
			fboSupported = false;
			return false;
		}
	}

	p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glBindTexture(GL_TEXTURE_2D, 0);
	return true;
}

void CShaderManager::UpdateLightMood(std::size_t light_id, float fog_start, float fog_end, const float* env_fog_col) {
	fogStart = std::max(15.f, fog_start);
	fogEnd   = std::max(fogStart + 35.f, std::max(fog_end, (float)param.forward_clip_distance));

	switch (light_id) {
		case 1: // Cloudy — crisp soft alpine powder
			sunDir[0] = 0.35f; sunDir[1] = 0.85f; sunDir[2] = 0.40f;
			sunColor[0] = 0.96f; sunColor[1] = 0.99f; sunColor[2] = 1.06f;
			skyColor[0] = 0.64f; skyColor[1] = 0.76f; skyColor[2] = 0.94f;
			groundColor[0] = 0.50f; groundColor[1] = 0.59f; groundColor[2] = 0.76f;
			rimColor[0] = 0.82f; rimColor[1] = 0.90f; rimColor[2] = 1.08f;
			fogColor[0] = 0.76f; fogColor[1] = 0.83f; fogColor[2] = 0.92f;
			break;
		case 2: // Evening — warm golden-hour alpine twilight
			sunDir[0] = 0.65f; sunDir[1] = 0.42f; sunDir[2] = 0.62f;
			sunColor[0] = 1.24f; sunColor[1] = 0.84f; sunColor[2] = 0.54f;
			skyColor[0] = 0.44f; skyColor[1] = 0.50f; skyColor[2] = 0.80f;
			groundColor[0] = 0.46f; groundColor[1] = 0.44f; groundColor[2] = 0.66f;
			rimColor[0] = 1.20f; rimColor[1] = 0.86f; rimColor[2] = 0.56f;
			fogColor[0] = 0.84f; fogColor[1] = 0.65f; fogColor[2] = 0.58f;
			break;
		case 3: // Night — starlit aurora holiday night
			sunDir[0] = 0.40f; sunDir[1] = 0.76f; sunDir[2] = 0.50f;
			sunColor[0] = 0.68f; sunColor[1] = 0.86f; sunColor[2] = 1.12f;
			skyColor[0] = 0.22f; skyColor[1] = 0.36f; skyColor[2] = 0.58f;
			groundColor[0] = 0.17f; groundColor[1] = 0.26f; groundColor[2] = 0.44f;
			rimColor[0] = 0.56f; rimColor[1] = 0.96f; rimColor[2] = 1.15f;
			fogColor[0] = 0.14f; fogColor[1] = 0.22f; fogColor[2] = 0.38f;
			break;
		case 0:
		default: // Sunny — crisp vibrant alpine day (comfortable snow contrast, zero glare blowout)
			sunDir[0] = 0.46f; sunDir[1] = 0.74f; sunDir[2] = 0.49f;
			sunColor[0] = 1.00f; sunColor[1] = 0.96f; sunColor[2] = 0.88f;
			skyColor[0] = 0.54f; skyColor[1] = 0.76f; skyColor[2] = 1.02f;
			groundColor[0] = 0.44f; groundColor[1] = 0.60f; groundColor[2] = 0.84f;
			rimColor[0] = 0.82f; rimColor[1] = 0.92f; rimColor[2] = 1.12f;
			fogColor[0] = 0.72f; fogColor[1] = 0.84f; fogColor[2] = 0.96f;
			break;
	}

	// Blend 35% of the course's custom env fog color so unique courses keep their personality
	if (env_fog_col) {
		for (int i = 0; i < 3; i++) {
			fogColor[i] = fogColor[i] * 0.65f + clamp(0.f, env_fog_col[i], 1.f) * 0.35f;
		}
	}
}

void CShaderManager::BeginSceneFBO(int width, int height) {
	if (!initialized) Init();
	fboActive = false;
	if (!HasPostProcess()) return;
	if (!EnsureFBOs(width, height)) return;

	p_glBindFramebuffer(GL_FRAMEBUFFER, sceneFBO);
	fboActive = true;
}

void CShaderManager::DrawFullscreenQuad() {
	glBegin(GL_QUADS);
	glTexCoord2f(0.f, 0.f); glVertex2f(-1.f, -1.f);
	glTexCoord2f(1.f, 0.f); glVertex2f( 1.f, -1.f);
	glTexCoord2f(1.f, 1.f); glVertex2f( 1.f,  1.f);
	glTexCoord2f(0.f, 1.f); glVertex2f(-1.f,  1.f);
	glEnd();
}

void CShaderManager::EndSceneFBOAndComposite(int width, int height, float time_sec) {
	(void)time_sec;
	if (!fboActive) return;
	fboActive = false;

	DisableScissor();
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_LIGHTING);
	glDisable(GL_BLEND);
	glDisable(GL_CULL_FACE);
	glDisable(GL_FOG);
	glEnable(GL_TEXTURE_2D);

	glMatrixMode(GL_PROJECTION);
	glPushMatrix();
	glLoadIdentity();
	glMatrixMode(GL_MODELVIEW);
	glPushMatrix();
	glLoadIdentity();

	// Pass 1: Bright Extract (Scene -> Bloom0 half-res)
	p_glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
	glViewport(0, 0, bloomW, bloomH);
	p_glUseProgram(progBright);
	p_glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, sceneTex);
	p_glUniform1i(p_glGetUniformLocation(progBright, "uScene"), 0);
	DrawFullscreenQuad();

	// Pass 2: Horizontal Gaussian Blur (Bloom0 -> Bloom1)
	p_glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[1]);
	p_glUseProgram(progBlur);
	glBindTexture(GL_TEXTURE_2D, bloomTex[0]);
	p_glUniform1i(p_glGetUniformLocation(progBlur, "uTex"), 0);
	p_glUniform2f(p_glGetUniformLocation(progBlur, "uTexelStep"), 2.0f / (float)bloomW, 0.f);
	DrawFullscreenQuad();

	// Pass 3: Vertical Gaussian Blur (Bloom1 -> Bloom0)
	p_glBindFramebuffer(GL_FRAMEBUFFER, bloomFBO[0]);
	glBindTexture(GL_TEXTURE_2D, bloomTex[1]);
	p_glUniform2f(p_glGetUniformLocation(progBlur, "uTexelStep"), 0.f, 2.0f / (float)bloomH);
	DrawFullscreenQuad();

	// Pass 4: Final Filmic + Bloom Composite to Screen (default FBO 0)
	p_glBindFramebuffer(GL_FRAMEBUFFER, 0);
	glViewport(0, 0, width, height);
	p_glUseProgram(progComposite);
	p_glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, sceneTex);
	p_glUniform1i(p_glGetUniformLocation(progComposite, "uScene"), 0);

	p_glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, bloomTex[0]);
	p_glUniform1i(p_glGetUniformLocation(progComposite, "uBloom"), 1);
	p_glUniform2f(p_glGetUniformLocation(progComposite, "uTexelSize"), 1.f / (float)std::max(1, width), 1.f / (float)std::max(1, height));

	DrawFullscreenQuad();

	// Cleanly restore GL state so SFML HUD draws razor-sharp on top!
	p_glActiveTexture(GL_TEXTURE1);
	glBindTexture(GL_TEXTURE_2D, 0);
	p_glActiveTexture(GL_TEXTURE0);
	glBindTexture(GL_TEXTURE_2D, 0);
	p_glUseProgram(0);

	glMatrixMode(GL_PROJECTION);
	glPopMatrix();
	glMatrixMode(GL_MODELVIEW);
	glPopMatrix();

	glEnable(GL_DEPTH_TEST);
	glEnable(GL_CULL_FACE);
}

void CShaderManager::BindTerrain(const TVector3d& camPos, bool isShiny, bool useAlphaMask) {
	(void)useAlphaMask;
	if (!shadersSupported || progTerrain == 0) return;

	p_glUseProgram(progTerrain);
	p_glUniform1i(p_glGetUniformLocation(progTerrain, "uTex"), 0);
	p_glUniform3f(p_glGetUniformLocation(progTerrain, "uCamPos"), (float)camPos.x, (float)camPos.y, (float)camPos.z);
	p_glUniform3f(p_glGetUniformLocation(progTerrain, "uSunDir"), sunDir[0], sunDir[1], sunDir[2]);
	p_glUniform3f(p_glGetUniformLocation(progTerrain, "uSunColor"), sunColor[0], sunColor[1], sunColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progTerrain, "uSkyColor"), skyColor[0], skyColor[1], skyColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progTerrain, "uGroundColor"), groundColor[0], groundColor[1], groundColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progTerrain, "uFogColor"), fogColor[0], fogColor[1], fogColor[2]);
	p_glUniform1f(p_glGetUniformLocation(progTerrain, "uFogStart"), fogStart);
	p_glUniform1f(p_glGetUniformLocation(progTerrain, "uFogEnd"), fogEnd);
	p_glUniform1f(p_glGetUniformLocation(progTerrain, "uIsShiny"), isShiny ? 1.f : 0.f);
}

void CShaderManager::SetTerrainShiny(bool isShiny) {
	if (!shadersSupported || progTerrain == 0) return;
	p_glUniform1f(p_glGetUniformLocation(progTerrain, "uIsShiny"), isShiny ? 1.f : 0.f);
}

void CShaderManager::BindProp(const TVector3d& camPos, TPropShaderMode mode, float swayAmt, float objSeed, float timeSec) {
	(void)camPos;
	if (!shadersSupported || progProp == 0) return;

	// Transform world sunDir and world up (0,1,0) into current camera eye-space using current view matrix
	GLfloat mv[16];
	glGetFloatv(GL_MODELVIEW_MATRIX, mv);

	// Note: For penguins/props whose modelview includes object translation/rotation,
	// we only want the camera view orientation. We read the upper 3x3 rotation of mv?
	// Wait: when BindProp is called right BEFORE object glPushMatrix/glTranslate/glRotate
	// (when ModelView IS purely the camera view matrix!), mv's upper 3x3 IS exact View space!
	float sEyeX = mv[0] * sunDir[0] + mv[4] * sunDir[1] + mv[8]  * sunDir[2];
	float sEyeY = mv[1] * sunDir[0] + mv[5] * sunDir[1] + mv[9]  * sunDir[2];
	float sEyeZ = mv[2] * sunDir[0] + mv[6] * sunDir[1] + mv[10] * sunDir[2];

	float uEyeX = mv[4];
	float uEyeY = mv[5];
	float uEyeZ = mv[6];

	p_glUseProgram(progProp);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uSunDirEye"), sEyeX, sEyeY, sEyeZ);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uUpEye"), uEyeX, uEyeY, uEyeZ);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uSunColor"), sunColor[0], sunColor[1], sunColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uSkyColor"), skyColor[0], skyColor[1], skyColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uGroundColor"), groundColor[0], groundColor[1], groundColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uRimColor"), rimColor[0], rimColor[1], rimColor[2]);
	p_glUniform3f(p_glGetUniformLocation(progProp, "uFogColor"), fogColor[0], fogColor[1], fogColor[2]);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uFogStart"), fogStart);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uFogEnd"), fogEnd);
	p_glUniform1i(p_glGetUniformLocation(progProp, "uPropMode"), (int)mode);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uSwayAmt"), swayAmt);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uObjSeed"), objSeed);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uTime"), timeSec);
}

void CShaderManager::SetPropInstance(TPropShaderMode mode, float swayAmt, float objSeed, float timeSec) {
	if (!shadersSupported || progProp == 0) return;
	p_glUniform1i(p_glGetUniformLocation(progProp, "uPropMode"), (int)mode);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uSwayAmt"), swayAmt);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uObjSeed"), objSeed);
	p_glUniform1f(p_glGetUniformLocation(progProp, "uTime"), timeSec);
}

void CShaderManager::Unbind() {
	if (p_glUseProgram) {
		p_glUseProgram(0);
	}
}
