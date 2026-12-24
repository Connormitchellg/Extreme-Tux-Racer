/* --------------------------------------------------------------------
EXTREME TUXRACER - Sculpted High-Detail Stylized 3D World Props

Organic smooth-shaded 3D meshes compiled into GPU OpenGL display lists:
- Anatomically lofted, multi-color iridescent 3D Herring with curved fins
  and layered glossy eyes
- Scalloped, snow-laden drooping alpine pines & festive Christmas trees
  with spherical ornaments, fairy lights & 5-pointed 3D star toppers
- Silver-barked winter birch trees & puffy snow-dusted holly shrubs
- Billowing S-wave 3D slalom flags & festive garland start/finish gates

NOTE: All material/color changes stay strictly OpenGL 1.2+ spec compliant
(SetMat / glColor3ub outside or per-vertex inside GL_TRIANGLES with
GL_COLOR_MATERIAL enabled) for 100% Windows + SteamOS compatibility.
---------------------------------------------------------------------*/

#ifdef HAVE_CONFIG_H
#include <etr_config.h>
#endif

#include "models3d.h"
#include "ogl.h"
#include "mathlib.h"
#include <cmath>
#include <cstdint>
#include <algorithm>
#include <vector>

CModels3D Models3D;

namespace {

inline void SetMat(uint8_t r, uint8_t g, uint8_t b, uint8_t sr = 35, uint8_t sg = 35, uint8_t sb = 35, float shine = 18.f) {
	set_material(sf::Color(r, g, b, 255), sf::Color(sr, sg, sb, 255), shine);
}

inline uint8_t ClampU8(double v) {
	if (v < 0.0) return 0;
	if (v > 255.0) return 255;
	return (uint8_t)(v + 0.5);
}

struct Vtx {
	TVector3d p;
	TVector3d n;
	uint8_t r, g, b;
};

void EmitVtx(const Vtx& v) {
	glColor3ub(v.r, v.g, v.b);
	glNormal3d(v.n.x, v.n.y, v.n.z);
	glVertex3d(v.p.x, v.p.y, v.p.z);
}

void EmitFlatTri(const TVector3d& a, const TVector3d& b, const TVector3d& c) {
	TVector3d n = CrossProduct(b - a, c - a);
	double len = n.Length();
	if (len > 1e-8) { n.x /= len; n.y /= len; n.z /= len; }
	else n = TVector3d(0.0, 1.0, 0.0);
	glNormal3d(n.x, n.y, n.z);
	glVertex3d(a.x, a.y, a.z);
	glVertex3d(b.x, b.y, b.z);
	glVertex3d(c.x, c.y, c.z);
}

void EmitFlatQuad(const TVector3d& a, const TVector3d& b, const TVector3d& c, const TVector3d& d) {
	EmitFlatTri(a, b, c);
	EmitFlatTri(a, c, d);
}

// Smooth UV-sphere / ellipsoid with true analytical vertex normals (replaces blocky octahedrons!)
void EmitSmoothSphere(double cx, double cy, double cz,
                      double rx, double ry, double rz,
                      int stacks = 8, int slices = 12,
                      double lumpAmp = 0.0, double lumpFreq = 3.0) {
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < stacks; i++) {
		double phi0 = -M_PI * 0.5 + M_PI * i / stacks;
		double phi1 = -M_PI * 0.5 + M_PI * (i + 1) / stacks;
		double cp0 = std::cos(phi0), sp0 = std::sin(phi0);
		double cp1 = std::cos(phi1), sp1 = std::sin(phi1);

		for (int j = 0; j < slices; j++) {
			double th0 = 2.0 * M_PI * j / slices;
			double th1 = 2.0 * M_PI * (j + 1) / slices;

			auto evalPt = [&](double cp, double sp, double th, TVector3d& outP, TVector3d& outN) {
				double ct = std::cos(th), st = std::sin(th);
				double mod = 1.0;
				if (lumpAmp > 1e-5) {
					mod += lumpAmp * std::sin(th * lumpFreq) * cp * cp
					     + lumpAmp * 0.55 * std::cos(sp * 4.0 + th * (lumpFreq + 1.0));
				}
				double ux = cp * ct, uy = sp, uz = cp * st;
				outP = TVector3d(cx + ux * rx * mod, cy + uy * ry * mod, cz + uz * rz * mod);
				TVector3d n(ux / std::max(0.05, rx), uy / std::max(0.05, ry), uz / std::max(0.05, rz));
				n.Norm();
				outN = n;
			};

			TVector3d p00, n00, p01, n01, p10, n10, p11, n11;
			evalPt(cp0, sp0, th0, p00, n00);
			evalPt(cp0, sp0, th1, p01, n01);
			evalPt(cp1, sp1, th0, p10, n10);
			evalPt(cp1, sp1, th1, p11, n11);

			if (i > 0) {
				glNormal3d(n00.x, n00.y, n00.z); glVertex3d(p00.x, p00.y, p00.z);
				glNormal3d(n01.x, n01.y, n01.z); glVertex3d(p01.x, p01.y, p01.z);
				glNormal3d(n11.x, n11.y, n11.z); glVertex3d(p11.x, p11.y, p11.z);
			}
			if (i < stacks - 1) {
				glNormal3d(n00.x, n00.y, n00.z); glVertex3d(p00.x, p00.y, p00.z);
				glNormal3d(n11.x, n11.y, n11.z); glVertex3d(p11.x, p11.y, p11.z);
				glNormal3d(n10.x, n10.y, n10.z); glVertex3d(p10.x, p10.y, p10.z);
			}
		}
	}
	glEnd();
}

// Smooth cylindrical/tapered branch segment with true smooth per-vertex normals
void EmitSmoothCylinder(double y0, double y1, double r0, double r1, int segs,
                        double x0 = 0.0, double z0 = 0.0, double x1 = 0.0, double z1 = 0.0) {
	double dy = std::max(1e-5, y1 - y0);
	double slopeN = (r0 - r1) / dy;

	glBegin(GL_TRIANGLES);
	for (int i = 0; i < segs; i++) {
		double a0 = (2.0 * M_PI * i) / segs;
		double a1 = (2.0 * M_PI * (i + 1)) / segs;
		double c0 = std::cos(a0), s0 = std::sin(a0);
		double c1 = std::cos(a1), s1 = std::sin(a1);

		TVector3d n0(c0, slopeN, s0); n0.Norm();
		TVector3d n1(c1, slopeN, s1); n1.Norm();

		TVector3d p00(x0 + r0 * c0, y0, z0 + r0 * s0);
		TVector3d p01(x0 + r0 * c1, y0, z0 + r0 * s1);
		TVector3d p10(x1 + r1 * c0, y1, z1 + r1 * s0);
		TVector3d p11(x1 + r1 * c1, y1, z1 + r1 * s1);

		glNormal3d(n1.x, n1.y, n1.z); glVertex3d(p01.x, p01.y, p01.z);
		glNormal3d(n0.x, n0.y, n0.z); glVertex3d(p00.x, p00.y, p00.z);
		glNormal3d(n0.x, n0.y, n0.z); glVertex3d(p10.x, p10.y, p10.z);

		if (r1 > 1e-5) {
			glNormal3d(n1.x, n1.y, n1.z); glVertex3d(p01.x, p01.y, p01.z);
			glNormal3d(n0.x, n0.y, n0.z); glVertex3d(p10.x, p10.y, p10.z);
			glNormal3d(n1.x, n1.y, n1.z); glVertex3d(p11.x, p11.y, p11.z);
		}
	}
	glEnd();
}

void EmitBox(double x0, double y0, double z0, double x1, double y1, double z1) {
	TVector3d p000(x0, y0, z0), p100(x1, y0, z0), p110(x1, y1, z0), p010(x0, y1, z0);
	TVector3d p001(x0, y0, z1), p101(x1, y0, z1), p111(x1, y1, z1), p011(x0, y1, z1);

	glBegin(GL_TRIANGLES);
	EmitFlatQuad(p001, p101, p111, p011);
	EmitFlatQuad(p100, p000, p010, p110);
	EmitFlatQuad(p101, p100, p110, p111);
	EmitFlatQuad(p000, p001, p011, p010);
	EmitFlatQuad(p011, p111, p110, p010);
	EmitFlatQuad(p000, p100, p101, p001);
	glEnd();
}

// True 5-pointed sculpted 3D Christmas star topper!
void EmitStar5(double cx, double cy, double cz, double outerR, double innerR, double depth) {
	TVector3d front(cx, cy, cz + depth);
	TVector3d back(cx, cy, cz - depth);
	TVector3d pts[10];
	for (int i = 0; i < 10; i++) {
		double a = M_PI * 0.5 + (2.0 * M_PI * i) / 10.0;
		double r = (i % 2 == 0) ? outerR : innerR;
		pts[i] = TVector3d(cx + r * std::cos(a), cy + r * std::sin(a), cz);
	}
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < 10; i++) {
		int j = (i + 1) % 10;
		EmitFlatTri(front, pts[i], pts[j]);
		EmitFlatTri(back, pts[j], pts[i]);
	}
	glEnd();
}

// Organic scalloped, gently drooping alpine pine bough tier with thick puffy snow blanket!
void EmitScallopedBoughTier(double y_bot, double y_top, double r_bot, double r_top,
                            int lobes, double angle_offset,
                            uint8_t pr, uint8_t pg, uint8_t pb,
                            double snow_frac = 0.42) {
	const int segs = lobes * 3; // 3 smooth sub-segments per branch lobe (18-24 radial segs)
	const int rings = 4;        // vertical curve rings for soft snow-laden bough droop
	double h = y_top - y_bot;

	// Helper to compute point + organic color/normal on the scalloped evergreen tier
	auto evalBough = [&](int ri, int si, double rScale, double yOffset, TVector3d& outP, TVector3d& outN) {
		double t = (double)ri / (double)rings; // 0 = drooping outer rim, 1 = upper apex/neck
		double a = angle_offset + (2.0 * M_PI * si) / segs;

		// Scalloped radial bough fingers (strongest at outer rim, smooth near trunk)
		double wave = std::cos(a * lobes);
		double droopFactor = (1.0 - t);
		double radialScallop = 1.0 + 0.13 * wave * droopFactor;
		double rCurve = r_bot * std::pow(1.0 - t, 0.88) + r_top * t;
		double r = rCurve * radialScallop * rScale;

		// Gentle snow-laden downward droop at the bough finger tips
		double yDroop = -0.022 * h * (0.5 + 0.5 * wave) * droopFactor * droopFactor;
		double y = y_bot + h * t + yDroop + yOffset;

		outP = TVector3d(r * std::cos(a), y, r * std::sin(a));

		// Smooth outward+upward organic normal (slightly perturbed by lobe angle for rich shading!)
		double slope = (r_bot - r_top) / std::max(0.05, h);
		double tangentPerturb = -0.18 * std::sin(a * lobes) * droopFactor;
		double nx = std::cos(a) - tangentPerturb * std::sin(a);
		double nz = std::sin(a) + tangentPerturb * std::cos(a);
		outN = TVector3d(nx, slope * 0.82 + 0.25 * t, nz);
		outN.Norm();
	};

	// 1. Sculpted evergreen boughs (gradient from rich deep forest green underneath to vibrant sunlit pine)
	SetMat(pr, pg, pb, 25, 40, 30, 14.f);
	glBegin(GL_TRIANGLES);
	for (int ri = 0; ri < rings; ri++) {
		double t0 = (double)ri / rings;
		double t1 = (double)(ri + 1) / rings;
		// Subtle vertical foliage richness gradient
		double br0 = 0.78 + 0.34 * t0;
		double br1 = 0.78 + 0.34 * t1;
		uint8_t c0r = ClampU8(pr * br0), c0g = ClampU8(pg * br0), c0b = ClampU8(pb * br0);
		uint8_t c1r = ClampU8(pr * br1), c1g = ClampU8(pg * br1), c1b = ClampU8(pb * br1);

		for (int si = 0; si < segs; si++) {
			TVector3d p00, n00, p01, n01, p10, n10, p11, n11;
			evalBough(ri,     si,     1.0, 0.0, p00, n00);
			evalBough(ri,     si + 1, 1.0, 0.0, p01, n01);
			evalBough(ri + 1, si,     1.0, 0.0, p10, n10);
			evalBough(ri + 1, si + 1, 1.0, 0.0, p11, n11);

			glColor3ub(c0r, c0g, c0b); glNormal3d(n01.x, n01.y, n01.z); glVertex3d(p01.x, p01.y, p01.z);
			glColor3ub(c0r, c0g, c0b); glNormal3d(n00.x, n00.y, n00.z); glVertex3d(p00.x, p00.y, p00.z);
			glColor3ub(c1r, c1g, c1b); glNormal3d(n10.x, n10.y, n10.z); glVertex3d(p10.x, p10.y, p10.z);

			if (!(ri == rings - 1 && r_top <= 1e-5)) {
				glColor3ub(c0r, c0g, c0b); glNormal3d(n01.x, n01.y, n01.z); glVertex3d(p01.x, p01.y, p01.z);
				glColor3ub(c1r, c1g, c1b); glNormal3d(n10.x, n10.y, n10.z); glVertex3d(p10.x, p10.y, p10.z);
				glColor3ub(c1r, c1g, c1b); glNormal3d(n11.x, n11.y, n11.z); glVertex3d(p11.x, p11.y, p11.z);
			}
		}
	}
	glEnd();

	// 2. Underside shaded evergreen cap so branches feel volumetric from below
	SetMat(ClampU8(pr * 0.55), ClampU8(pg * 0.58), ClampU8(pb * 0.65), 8, 8, 12, 4.f);
	glBegin(GL_TRIANGLES);
	TVector3d center(0.0, y_bot + h * 0.04, 0.0);
	for (int si = 0; si < segs; si++) {
		TVector3d p0, n0, p1, n1;
		evalBough(0, si, 1.0, 0.0, p0, n0);
		evalBough(0, si + 1, 1.0, 0.0, p1, n1);
		glNormal3d(0.0, -1.0, 0.0);
		glVertex3d(center.x, center.y, center.z);
		glVertex3d(p0.x, p0.y, p0.z);
		glVertex3d(p1.x, p1.y, p1.z);
	}
	glEnd();

	// 3. Thick puffy sculpted snow mantle draping organically down over the upper bough lobes!
	if (snow_frac > 0.05) {
		SetMat(236, 245, 255, 110, 128, 150, 28.f);
		double tStart = 1.0 - snow_frac;
		const int sRings = 3;

		auto evalSnow = [&](int ri, int si, TVector3d& outP, TVector3d& outN) {
			double st = (double)ri / (double)sRings;
			double a = angle_offset + (2.0 * M_PI * si) / segs;
			double wave = std::cos(a * lobes);
			// Snow drapes further down the scalloped bough fingers!
			double lobeDip = 0.14 * (0.5 + 0.5 * wave) * (1.0 - st);
			double t = clamp(0.05, tStart - lobeDip + (1.0 - tStart + lobeDip) * st, 1.0);

			double rCurve = r_bot * std::pow(1.0 - t, 0.88) + r_top * t;
			double r = rCurve * (1.0 + 0.13 * wave * (1.0 - t)) * (1.045 - 0.025 * st);
			// Rounded snow pillow thickness on top of the branches
			double puff = (0.024 + 0.014 * std::sin(st * M_PI)) * h;
			double yDroop = -0.022 * h * (0.5 + 0.5 * wave) * (1.0 - t) * (1.0 - t);
			double y = y_bot + h * t + yDroop + puff;

			outP = TVector3d(r * std::cos(a), y, r * std::sin(a));
			double slope = (r_bot - r_top) / std::max(0.05, h);
			outN = TVector3d(std::cos(a), slope * 0.95 + 0.45 * st, std::sin(a));
			outN.Norm();
		};

		glBegin(GL_TRIANGLES);
		for (int ri = 0; ri < sRings; ri++) {
			// Soft cool alpine-blue snow edge curling into crisp snow-white top
			uint8_t r0 = (ri == 0) ? 206 : 238;
			uint8_t g0 = (ri == 0) ? 225 : 246;
			uint8_t b0 = (ri == 0) ? 248 : 255;
			uint8_t r1 = 244, g1 = 250, b1 = 255;

			for (int si = 0; si < segs; si++) {
				TVector3d p00, n00, p01, n01, p10, n10, p11, n11;
				evalSnow(ri,     si,     p00, n00);
				evalSnow(ri,     si + 1, p01, n01);
				evalSnow(ri + 1, si,     p10, n10);
				evalSnow(ri + 1, si + 1, p11, n11);

				glColor3ub(r0, g0, b0); glNormal3d(n01.x, n01.y, n01.z); glVertex3d(p01.x, p01.y, p01.z);
				glColor3ub(r0, g0, b0); glNormal3d(n00.x, n00.y, n00.z); glVertex3d(p00.x, p00.y, p00.z);
				glColor3ub(r1, g1, b1); glNormal3d(n10.x, n10.y, n10.z); glVertex3d(p10.x, p10.y, p10.z);

				if (!(ri == sRings - 1 && r_top <= 1e-5)) {
					glColor3ub(r0, g0, b0); glNormal3d(n01.x, n01.y, n01.z); glVertex3d(p01.x, p01.y, p01.z);
					glColor3ub(r1, g1, b1); glNormal3d(n10.x, n10.y, n10.z); glVertex3d(p10.x, p10.y, p10.z);
					glColor3ub(r1, g1, b1); glNormal3d(n11.x, n11.y, n11.z); glVertex3d(p11.x, p11.y, p11.z);
				}
			}
		}
		glEnd();
	}
}

// Sculpted snow-drift root collar that organically melts tree trunks & shrubs into the snowy slope!
void EmitSnowRootCollar(double innerR, double outerR, double peakH) {
	const int segs = 14;
	SetMat(236, 246, 255, 100, 120, 145, 22.f);
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < segs; i++) {
		double a0 = (2.0 * M_PI * i) / segs;
		double a1 = (2.0 * M_PI * (i + 1)) / segs;
		double rMod0 = 1.0 + 0.14 * std::sin(a0 * 3.0 + 0.5);
		double rMod1 = 1.0 + 0.14 * std::sin(a1 * 3.0 + 0.5);

		TVector3d in0(innerR * std::cos(a0), peakH, innerR * std::sin(a0));
		TVector3d in1(innerR * std::cos(a1), peakH, innerR * std::sin(a1));
		TVector3d out0(outerR * rMod0 * std::cos(a0), -0.025, outerR * rMod0 * std::sin(a0));
		TVector3d out1(outerR * rMod1 * std::cos(a1), -0.025, outerR * rMod1 * std::sin(a1));

		TVector3d n0(std::cos(a0) * 0.45, 0.89, std::sin(a0) * 0.45);
		TVector3d n1(std::cos(a1) * 0.45, 0.89, std::sin(a1) * 0.45);

		glColor3ub(224, 238, 255); glNormal3d(n0.x, n0.y, n0.z); glVertex3d(in0.x, in0.y, in0.z);
		glColor3ub(242, 249, 255); glNormal3d(0.0, 1.0, 0.0);    glVertex3d(out0.x, out0.y, out0.z);
		glColor3ub(242, 249, 255); glNormal3d(0.0, 1.0, 0.0);    glVertex3d(out1.x, out1.y, out1.z);

		glColor3ub(224, 238, 255); glNormal3d(n0.x, n0.y, n0.z); glVertex3d(in0.x, in0.y, in0.z);
		glColor3ub(242, 249, 255); glNormal3d(0.0, 1.0, 0.0);    glVertex3d(out1.x, out1.y, out1.z);
		glColor3ub(224, 238, 255); glNormal3d(n1.x, n1.y, n1.z); glVertex3d(in1.x, in1.y, in1.z);
	}
	glEnd();
}

// --------------------------------------------------------------------
// 1. Snowy Alpine Pine (aligned cleanly to PolyArr[1] hitbox cone)
// --------------------------------------------------------------------
void BuildSnowyPine() {
	// Snow-drift root collar melting the trunk into the slope
	EmitSnowRootCollar(0.14, 0.42, 0.065);
	// Flared smooth alpine cedar trunk
	SetMat(96, 62, 38, 18, 12, 8, 8.f);
	EmitSmoothCylinder(0.0, 0.08, 0.19, 0.145, 10);
	EmitSmoothCylinder(0.08, 0.25, 0.145, 0.095, 10);

	// 4 scalloped snow-draped pine bough tiers
	EmitScallopedBoughTier(0.17, 0.47, 0.80, 0.34, 7, 0.0,  22, 90, 56, 0.42);
	EmitScallopedBoughTier(0.37, 0.67, 0.62, 0.24, 7, 0.45, 26, 102, 62, 0.46);
	EmitScallopedBoughTier(0.56, 0.84, 0.43, 0.14, 6, 0.20, 30, 114, 68, 0.50);
	EmitScallopedBoughTier(0.74, 1.00, 0.26, 0.00, 6, 0.62, 34, 124, 74, 0.58);

	// Warm glowing spherical fairy lights tucked along the scalloped bough tips
	SetMat(255, 218, 92, 255, 245, 190, 64.f);
	const double light_tiers[3][2] = { {0.22, 0.72}, {0.42, 0.55}, {0.61, 0.36} };
	for (int t = 0; t < 3; t++) {
		int count = 5 - t;
		for (int i = 0; i < count; i++) {
			double a = t * 1.15 + (2.0 * M_PI * i) / count;
			EmitSmoothSphere(light_tiers[t][1] * std::cos(a), light_tiers[t][0], light_tiers[t][1] * std::sin(a),
			                 0.045, 0.045, 0.045, 6, 8);
		}
	}
}

// --------------------------------------------------------------------
// 2. Festive Decorated Christmas Pine (scalloped boughs + baubles + 5-pt star)
// --------------------------------------------------------------------
void BuildChristmasPine() {
	EmitSnowRootCollar(0.14, 0.44, 0.065);
	SetMat(88, 54, 34, 18, 12, 8, 8.f);
	EmitSmoothCylinder(0.0, 0.08, 0.19, 0.145, 10);
	EmitSmoothCylinder(0.08, 0.24, 0.145, 0.095, 10);

	EmitScallopedBoughTier(0.17, 0.47, 0.80, 0.34, 8, 0.0,  16, 88, 48, 0.34);
	EmitScallopedBoughTier(0.36, 0.66, 0.62, 0.24, 7, 0.40, 20, 100, 54, 0.38);
	EmitScallopedBoughTier(0.55, 0.83, 0.44, 0.14, 7, 0.80, 24, 112, 60, 0.42);
	EmitScallopedBoughTier(0.73, 0.96, 0.27, 0.00, 6, 0.25, 28, 122, 66, 0.46);

	// Smooth glossy spherical ornaments (crimson, champagne-gold, glacier-cyan)
	const uint8_t cols[3][3] = { {236, 38, 52}, {255, 206, 54}, {66, 198, 255} };
	const double tiers[3][2] = { {0.22, 0.74}, {0.42, 0.56}, {0.61, 0.37} };
	for (int t = 0; t < 3; t++) {
		int n = 6 - t;
		for (int i = 0; i < n; i++) {
			int ci = (i + t) % 3;
			SetMat(cols[ci][0], cols[ci][1], cols[ci][2], 240, 240, 240, 72.f);
			double a = t * 0.65 + (2.0 * M_PI * i) / n;
			EmitSmoothSphere(tiers[t][1] * std::cos(a), tiers[t][0], tiers[t][1] * std::sin(a),
			                 0.062, 0.062, 0.062, 7, 10);
		}
	}

	// True sculpted 5-pointed golden Christmas Star topper!
	SetMat(255, 214, 52, 255, 248, 185, 88.f);
	EmitStar5(0.0, 1.01, 0.0, 0.135, 0.056, 0.042);
}

// --------------------------------------------------------------------
// 3. Northern Blue Spruce (deep arctic teal-pine)
// --------------------------------------------------------------------
void BuildSpruceDark() {
	EmitSnowRootCollar(0.13, 0.40, 0.065);
	SetMat(78, 52, 36, 14, 10, 8, 8.f);
	EmitSmoothCylinder(0.0, 0.09, 0.18, 0.135, 10);
	EmitSmoothCylinder(0.09, 0.26, 0.135, 0.09, 10);

	EmitScallopedBoughTier(0.17, 0.47, 0.79, 0.33, 7, 0.15, 18, 76, 86, 0.38);
	EmitScallopedBoughTier(0.37, 0.67, 0.60, 0.23, 7, 0.55, 22, 88, 98, 0.42);
	EmitScallopedBoughTier(0.56, 0.84, 0.42, 0.13, 6, 0.95, 26, 98, 108, 0.46);
	EmitScallopedBoughTier(0.74, 1.00, 0.26, 0.00, 6, 0.35, 32, 110, 120, 0.54);
}

// --------------------------------------------------------------------
// 4. Layered Alpine Cedar (5 rich lush tiers)
// --------------------------------------------------------------------
void BuildSpruceCedar() {
	EmitSnowRootCollar(0.13, 0.40, 0.065);
	SetMat(96, 62, 40, 16, 12, 8, 8.f);
	EmitSmoothCylinder(0.0, 0.08, 0.18, 0.135, 10);
	EmitSmoothCylinder(0.08, 0.24, 0.135, 0.09, 10);

	EmitScallopedBoughTier(0.17, 0.41, 0.79, 0.38, 7, 0.0, 30, 94, 48, 0.36);
	EmitScallopedBoughTier(0.32, 0.56, 0.66, 0.30, 7, 0.42, 34, 104, 52, 0.40);
	EmitScallopedBoughTier(0.47, 0.71, 0.52, 0.22, 6, 0.84, 38, 114, 58, 0.44);
	EmitScallopedBoughTier(0.63, 0.86, 0.37, 0.13, 6, 0.26, 44, 122, 64, 0.48);
	EmitScallopedBoughTier(0.78, 1.00, 0.23, 0.00, 5, 0.68, 50, 130, 70, 0.54);
}

// --------------------------------------------------------------------
// 5. Silver-Barked Winter Birch (aligned to PolyArr[2] slender trunk)
// --------------------------------------------------------------------
void BuildBarrenTree() {
	EmitSnowRootCollar(0.13, 0.36, 0.06);
	// Creamy-white birch bark with natural dark horizontal bark bands
	SetMat(216, 214, 210, 40, 42, 46, 12.f);
	EmitSmoothCylinder(0.0, 0.22, 0.17, 0.14, 10);
	EmitSmoothCylinder(0.25, 0.48, 0.138, 0.11, 10, 0.0, 0.0, 0.03, -0.02);
	EmitSmoothCylinder(0.51, 0.78, 0.108, 0.06, 8, 0.03, -0.02, 0.05, -0.04);

	// Dark charcoal birch bark accent rings
	SetMat(58, 54, 56, 15, 15, 18, 6.f);
	EmitSmoothCylinder(0.21, 0.255, 0.144, 0.140, 10);
	EmitSmoothCylinder(0.47, 0.515, 0.114, 0.110, 10, 0.03, -0.02, 0.03, -0.02);

	// 4 graceful smooth angled silver-birch limbs
	SetMat(194, 190, 186, 30, 30, 34, 10.f);
	EmitSmoothCylinder(0.38, 0.73, 0.075, 0.028, 8,  0.01, 0.0,  0.38,  0.20);
	EmitSmoothCylinder(0.42, 0.79, 0.070, 0.025, 8,  0.01, 0.0, -0.36,  0.19);
	EmitSmoothCylinder(0.50, 0.85, 0.062, 0.022, 8,  0.03,-0.02, 0.15, -0.38);
	EmitSmoothCylinder(0.58, 0.93, 0.055, 0.020, 8,  0.04,-0.03,-0.24, -0.26);

	// Soft puffy rounded snow pillows resting on the birch boughs
	SetMat(238, 246, 255, 100, 120, 145, 26.f);
	EmitSmoothSphere( 0.34, 0.74,  0.18, 0.16, 0.085, 0.14, 7, 10, 0.08, 3.0);
	EmitSmoothSphere(-0.33, 0.80,  0.17, 0.16, 0.085, 0.14, 7, 10, 0.08, 3.0);
	EmitSmoothSphere( 0.14, 0.86, -0.34, 0.15, 0.075, 0.14, 7, 10, 0.08, 3.0);
	EmitSmoothSphere(-0.22, 0.94, -0.23, 0.13, 0.070, 0.13, 7, 10, 0.08, 3.0);
}

// --------------------------------------------------------------------
// 6. Lush Snowy Evergreen Holly Shrub (aligned to PolyArr[3] dome)
// --------------------------------------------------------------------
void BuildShrub() {
	EmitSnowRootCollar(0.42, 0.78, 0.09);
	// 5 clustered organic smooth evergreen foliage cushions
	SetMat(24, 98, 56, 28, 42, 34, 14.f);
	EmitSmoothSphere( 0.00, 0.34,  0.00, 0.62, 0.40, 0.62, 9, 14, 0.07, 4.0);
	SetMat(20, 86, 48, 24, 36, 30, 12.f);
	EmitSmoothSphere(-0.34, 0.25,  0.22, 0.42, 0.29, 0.42, 8, 12, 0.07, 3.0);
	EmitSmoothSphere( 0.35, 0.27, -0.18, 0.42, 0.30, 0.42, 8, 12, 0.07, 3.0);
	SetMat(30, 108, 62, 28, 44, 34, 14.f);
	EmitSmoothSphere( 0.24, 0.24,  0.34, 0.36, 0.25, 0.36, 8, 12, 0.06, 3.0);
	EmitSmoothSphere(-0.24, 0.26, -0.32, 0.36, 0.26, 0.36, 8, 12, 0.06, 3.0);

	// Puffy rounded snow caps nestled on top of the shrub lobes
	SetMat(238, 247, 255, 110, 130, 150, 28.f);
	EmitSmoothSphere( 0.00, 0.62,  0.00, 0.46, 0.19, 0.46, 8, 12, 0.06, 3.0);
	EmitSmoothSphere(-0.33, 0.45,  0.21, 0.30, 0.14, 0.30, 7, 10, 0.06, 3.0);
	EmitSmoothSphere( 0.34, 0.47, -0.17, 0.30, 0.14, 0.30, 7, 10, 0.06, 3.0);

	// Glossy spherical festive crimson holly berries (clustered in cute trios!)
	SetMat(236, 30, 48, 235, 175, 175, 64.f);
	const double berries[6][3] = {
		{ 0.30, 0.48,  0.42}, { 0.38, 0.44,  0.36},
		{-0.32, 0.44, -0.38}, {-0.24, 0.48, -0.42},
		{ 0.16, 0.62, -0.26}, {-0.44, 0.34,  0.32}
	};
	for (int i = 0; i < 6; i++) {
		EmitSmoothSphere(berries[i][0], berries[i][1], berries[i][2], 0.068, 0.068, 0.068, 6, 8);
	}
}

// --------------------------------------------------------------------
// 7. Hero Sculpted 3D Iridescent Herring (smooth lofted body, sculpted
//    curved fins & layered cartoon-glossy eyes!)
// --------------------------------------------------------------------
void BuildHerring() {
	const double cy = 0.56;

	// ---- A. Smooth Parametric Lofted Fish Body (16 lengthwise stations x 16 radial segs) ----
	// x runs from nose (+0.88) to tail wrist (-0.58)
	const int NX = 16;
	const int NR = 16;

	// Profile functions along s in [0, 1] (0 = rounded nose tip, 1 = slender tail wrist)
	auto fishProfile = [&](double s, double& x, double& yCenter, double& rxHeight, double& rzWidth) {
		x = 0.88 - s * 1.46; // +0.88 -> -0.58
		// Gentle natural fish spine arch (slightly higher near shoulders)
		yCenter = cy + 0.03 * std::sin(s * M_PI);

		// Classic plump streamlined herring silhouette:
		// Rounded snout opening fast, fullest around s=0.32, gracefully tapering to narrow tail root
		double snout = std::pow(std::sin(clamp(0.0, s * 1.55, 1.0) * M_PI * 0.5), 0.68);
		double taper = std::pow(clamp(0.0, 1.0 - std::max(0.0, (s - 0.24) / 0.76), 1.0), 0.78);
		double bodyShape = snout * (0.16 + 0.84 * taper);

		rxHeight = 0.33 * bodyShape; // vertical half-height (taller streamlined herring!)
		rzWidth  = 0.21 * bodyShape; // plump rounded sides
		if (s <= 0.001) { rxHeight = 0.002; rzWidth = 0.002; }
		if (s >= 0.999) { rxHeight = 0.065; rzWidth = 0.035; }
	};

	// Precompute vertex grid + smooth averaged vertex normals!
	std::vector<std::vector<Vtx>> grid(NX + 1, std::vector<Vtx>(NR));
	for (int i = 0; i <= NX; i++) {
		double s = (double)i / (double)NX;
		double x, yc, ry, rz;
		fishProfile(s, x, yc, ry, rz);

		for (int j = 0; j < NR; j++) {
			double a = (2.0 * M_PI * j) / (double)NR; // 0 = top dorsal, pi/2 = left flank, pi = belly
			double ca = std::cos(a); // +1 top, -1 bottom
			double sa = std::sin(a); // +1 left (+Z), -1 right (-Z)

			// Slight fuller curve on upper back, sleeker belly
			double yOff = ry * ca * (ca > 0 ? 1.02 : 0.92);
			double zOff = rz * sa;

			// Cute subtle mouth tuck right under the snout tip
			double xAdj = x;
			if (s < 0.08 && ca < -0.2) {
				xAdj -= 0.025 * (1.0 - s / 0.08) * (-ca);
			}

			Vtx& v = grid[i][j];
			v.p = TVector3d(xAdj, yc + yOff, zOff);
			v.n = TVector3d(0.0, 0.0, 0.0);

			// Iridescent ocean-sapphire -> electric cyan -> pearlescent silver-white belly!
			// Plus a shimmering champagne-gold gill accent band near s = 0.24!
			double dorsalT = clamp(0.0, (ca + 1.0) * 0.5, 1.0); // 0 = belly, 1 = top ridge
			double rCol, gCol, bCol;
			if (dorsalT > 0.55) {
				double u = (dorsalT - 0.55) / 0.45;
				// Electric turquoise -> deep cobalt-sapphire dorsal back
				rCol = 58.0  * (1.0 - u) + 18.0 * u;
				gCol = 204.0 * (1.0 - u) + 92.0 * u;
				bCol = 248.0 * (1.0 - u) + 226.0 * u;
			} else if (dorsalT > 0.25) {
				double u = (dorsalT - 0.25) / 0.30;
				// Pearlescent ice-silver -> bright turquoise lateral stripe
				rCol = 224.0 * (1.0 - u) + 58.0 * u;
				gCol = 242.0 * (1.0 - u) + 204.0 * u;
				bCol = 255.0 * (1.0 - u) + 248.0 * u;
			} else {
				// Silky pearl-white underside
				rCol = 232.0; gCol = 244.0; bCol = 255.0;
			}

			// Subtle shimmering gold-cyan gill arch curve around s ~ 0.25
			double gillDist = std::fabs(s - (0.25 - 0.04 * std::fabs(ca)));
			if (gillDist < 0.022 && std::fabs(sa) > 0.45) {
				double gBlend = (1.0 - gillDist / 0.022) * 0.45;
				rCol = rCol * (1.0 - gBlend) + 255.0 * gBlend;
				gCol = gCol * (1.0 - gBlend) + 218.0 * gBlend;
				bCol = bCol * (1.0 - gBlend) + 95.0  * gBlend;
			}

			v.r = ClampU8(rCol);
			v.g = ClampU8(gCol);
			v.b = ClampU8(bCol);
		}
	}

	// Accumulate smooth per-vertex normals across all body quads
	for (int i = 0; i < NX; i++) {
		for (int j = 0; j < NR; j++) {
			int jn = (j + 1) % NR;
			const TVector3d& a = grid[i][j].p;
			const TVector3d& b = grid[i][jn].p;
			const TVector3d& c = grid[i + 1][jn].p;
			const TVector3d& d = grid[i + 1][j].p;

			TVector3d fn1 = CrossProduct(b - a, c - a);
			TVector3d fn2 = CrossProduct(c - a, d - a);
			grid[i][j].n     += fn1 + fn2;
			grid[i][jn].n    += fn1;
			grid[i + 1][jn].n += fn1 + fn2;
			grid[i + 1][j].n += fn2;
		}
	}
	for (int i = 0; i <= NX; i++) {
		for (int j = 0; j < NR; j++) {
			if (i == 0) {
				grid[i][j].n = TVector3d(1.0, 0.0, 0.0);
			} else {
				grid[i][j].n.Norm();
			}
		}
	}

	// Emit smooth lofted body
	SetMat(100, 200, 255, 220, 245, 255, 92.f);
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < NX; i++) {
		for (int j = 0; j < NR; j++) {
			int jn = (j + 1) % NR;
			EmitVtx(grid[i][j]);
			EmitVtx(grid[i][jn]);
			EmitVtx(grid[i + 1][jn]);

			EmitVtx(grid[i][j]);
			EmitVtx(grid[i + 1][jn]);
			EmitVtx(grid[i + 1][j]);
		}
	}
	glEnd();

	// ---- B. Sculpted 3D Sweeping Forked Tail Fin (curved golden-amber crescent with thickness!) ----
	SetMat(255, 204, 48, 255, 245, 175, 88.f);
	{
		// Build a 6-strip curved forked caudal fin fanning cleanly out of the tail wrist (-0.54)
		const int FSEGS = 6;
		double rootX = -0.52;
		glBegin(GL_TRIANGLES);
		for (int side = -1; side <= 1; side += 2) { // +Z and -Z faces for true 3D thickness
			double zRoot = side * 0.028;
			double zTip  = side * 0.008;
			for (int k = 0; k < FSEGS; k++) {
				double u0 = -1.0 + 2.0 * (double)k / FSEGS;       // -1 (bottom) .. +1 (top)
				double u1 = -1.0 + 2.0 * (double)(k + 1) / FSEGS;

				auto tailTip = [&](double u, TVector3d& outR, TVector3d& outT) {
					double au = std::fabs(u);
					// Deep graceful crescent fork (tips reach x = -1.08, center notch at x = -0.76)
					double tx = -0.76 - 0.34 * std::pow(au, 1.35);
					double ty = cy + u * 0.42;
					double tz = zTip + 0.03 * std::sin(u * M_PI * 0.5); // subtle organic S-flick!
					outR = TVector3d(rootX, cy + u * 0.065, zRoot);
					outT = TVector3d(tx, ty, tz);
				};

				TVector3d r0, t0, r1, t1;
				tailTip(u0, r0, t0);
				tailTip(u1, r1, t1);

				TVector3d n(0.0, 0.0, (double)side);
				// Rich amber-gold root fading to bright gleaming sun-gold fin tips
				auto emitFinVtx = [&](const TVector3d& p, bool isTip) {
					if (isTip) glColor3ub(255, 224, 86);
					else       glColor3ub(238, 152, 24);
					glNormal3d(n.x, n.y, n.z);
					glVertex3d(p.x, p.y, p.z);
				};

				if (side > 0) {
					emitFinVtx(r0, false); emitFinVtx(t0, true); emitFinVtx(t1, true);
					emitFinVtx(r0, false); emitFinVtx(t1, true); emitFinVtx(r1, false);
				} else {
					emitFinVtx(r0, false); emitFinVtx(t1, true); emitFinVtx(t0, true);
					emitFinVtx(r0, false); emitFinVtx(r1, false); emitFinVtx(t1, true);
				}
			}
		}
		glEnd();
	}

	// ---- C. Sweeping Sculpted Dorsal Fin along upper back (4 curved segments) ----
	{
		const int DSEGS = 4;
		glBegin(GL_TRIANGLES);
		for (int side = -1; side <= 1; side += 2) {
			double zBase = side * 0.022;
			double zTip  = side * 0.005;
			TVector3d n(0.0, 0.15, (double)side); n.Norm();
			for (int k = 0; k < DSEGS; k++) {
				double u0 = (double)k / DSEGS;
				double u1 = (double)(k + 1) / DSEGS;
				// Runs from x=+0.34 back to x=-0.26, sweeping gracefully backward
				auto dEval = [&](double u, TVector3d& bPt, TVector3d& tPt) {
					double bx = 0.34 - u * 0.56;
					double by = cy + 0.30 - 0.14 * u;
					double hFin = 0.28 * std::sin(std::pow(u, 0.65) * M_PI);
					bPt = TVector3d(bx, by, zBase);
					tPt = TVector3d(bx - 0.18 * (0.4 + 0.6 * u), by + hFin, zTip);
				};
				TVector3d b0, t0, b1, t1;
				dEval(u0, b0, t0);
				dEval(u1, b1, t1);

				auto emitD = [&](const TVector3d& p, bool tip) {
					if (tip) glColor3ub(255, 224, 86);
					else     glColor3ub(236, 158, 28);
					glNormal3d(n.x, n.y, n.z);
					glVertex3d(p.x, p.y, p.z);
				};
				if (side > 0) {
					emitD(b0, false); emitD(t0, true); emitD(t1, true);
					emitD(b0, false); emitD(t1, true); emitD(b1, false);
				} else {
					emitD(b0, false); emitD(t1, true); emitD(t0, true);
					emitD(b0, false); emitD(b1, false); emitD(t1, true);
				}
			}
		}
		glEnd();
	}

	// ---- D. Paired 3D Pectoral Side Fins + Cute Pelvic Fin ----
	glBegin(GL_TRIANGLES);
	for (int side = -1; side <= 1; side += 2) {
		double s = (double)side;
		TVector3d rootF(0.32, cy - 0.08, s * 0.16);
		TVector3d rootB(0.14, cy - 0.11, s * 0.17);
		TVector3d tipU(0.00, cy - 0.12, s * 0.40);
		TVector3d tipD(-0.08, cy - 0.24, s * 0.34);

		TVector3d n(0.15, 0.72, s * 0.68); n.Norm();
		auto emitPec = [&](const TVector3d& p, bool tip) {
			if (tip) glColor3ub(255, 220, 82);
			else     glColor3ub(240, 165, 32);
			glNormal3d(n.x, n.y, n.z);
			glVertex3d(p.x, p.y, p.z);
		};
		emitPec(rootF, false); emitPec(tipU, true); emitPec(tipD, true);
		emitPec(rootF, false); emitPec(tipD, true); emitPec(rootB, false);
	}
	// Small bottom anal fin
	{
		TVector3d a0(-0.14, cy - 0.20, 0.0);
		TVector3d a1(-0.40, cy - 0.11, 0.0);
		TVector3d aTip(-0.38, cy - 0.27, 0.0);
		glColor3ub(255, 206, 56);
		EmitFlatTri(a0, aTip, a1);
	}
	glEnd();

	// ---- E. Layered Cartoon-Glossy 3D Eyes (white sclera + dark pupil + tiny white sparkle!) ----
	for (int side = -1; side <= 1; side += 2) {
		double s = (double)side;
		// Crisp pearly white eye sclera
		SetMat(248, 252, 255, 255, 255, 255, 96.f);
		EmitSmoothSphere(0.55, cy + 0.075, s * 0.125, 0.082, 0.088, 0.048, 8, 12);

		// Deep glossy midnight-indigo pupil
		SetMat(12, 18, 34, 255, 255, 255, 110.f);
		EmitSmoothSphere(0.575, cy + 0.078, s * 0.156, 0.048, 0.056, 0.028, 7, 10);

		// Cute bright specular eye catchlight dot!
		SetMat(255, 255, 255, 255, 255, 255, 128.f);
		EmitSmoothSphere(0.592, cy + 0.102, s * 0.175, 0.017, 0.019, 0.014, 5, 8);
	}
}

// --------------------------------------------------------------------
// 8. 3D Festive Slalom Flag (smooth candy-cane pole + billowing 3D fabric)
// --------------------------------------------------------------------
void BuildFlag() {
	const int stripes = 6;
	for (int i = 0; i < stripes; i++) {
		double y0 = (double)i / stripes;
		double y1 = (double)(i + 1) / stripes;
		if (i % 2 == 0) SetMat(222, 30, 46, 150, 95, 95, 42.f);
		else SetMat(245, 248, 255, 150, 160, 175, 42.f);
		EmitSmoothCylinder(y0, y1, 0.070, 0.068, 10);
	}

	// Smooth gold finial sphere on top
	SetMat(255, 208, 48, 255, 245, 185, 80.f);
	EmitSmoothSphere(0.0, 1.03, 0.0, 0.11, 0.11, 0.11, 8, 12);

	// Curved S-wave billowing 3D fabric pennant (6 smooth horizontal segments!)
	const int WSEGS = 6;
	glBegin(GL_TRIANGLES);
	for (int i = 0; i < WSEGS; i++) {
		double u0 = (double)i / WSEGS;
		double u1 = (double)(i + 1) / WSEGS;

		auto flagPt = [&](double u, double vFrac, TVector3d& outP, TVector3d& outN) {
			double x = 0.05 + u * 1.02;
			double yTop = 0.98 - u * 0.16;
			double yBot = 0.62 + u * 0.18;
			double y = yBot + (yTop - yBot) * vFrac;
			double z = 0.085 * std::sin(u * M_PI * 1.75) * (0.25 + 0.75 * u);
			double dzdu = 0.085 * M_PI * 1.75 * std::cos(u * M_PI * 1.75);
			outP = TVector3d(x, y, z);
			outN = TVector3d(-dzdu * 0.6, 0.08, 1.0);
			outN.Norm();
		};

		// 3 vertical bands: crimson bottom, bright gold middle stripe, crimson top
		const double vBands[4] = { 0.0, 0.36, 0.64, 1.0 };
		for (int b = 0; b < 3; b++) {
			if (b == 1) glColor3ub(255, 212, 54);
			else        glColor3ub(224, 30, 48);

			TVector3d p00, n00, p10, n10, p11, n11, p01, n01;
			flagPt(u0, vBands[b],     p00, n00);
			flagPt(u1, vBands[b],     p10, n10);
			flagPt(u1, vBands[b + 1], p11, n11);
			flagPt(u0, vBands[b + 1], p01, n01);

			glNormal3d(n00.x, n00.y, n00.z); glVertex3d(p00.x, p00.y, p00.z);
			glNormal3d(n10.x, n10.y, n10.z); glVertex3d(p10.x, p10.y, p10.z);
			glNormal3d(n11.x, n11.y, n11.z); glVertex3d(p11.x, p11.y, p11.z);

			glNormal3d(n00.x, n00.y, n00.z); glVertex3d(p00.x, p00.y, p00.z);
			glNormal3d(n11.x, n11.y, n11.z); glVertex3d(p11.x, p11.y, p11.z);
			glNormal3d(n01.x, n01.y, n01.z); glVertex3d(p01.x, p01.y, p01.z);
		}
	}
	glEnd();
}

// --------------------------------------------------------------------
// 9. 3D Alpine Holiday Start & Finish Archways (smooth pillars, draped
//    garland with glowing bulbs, puffy snow cap)
// --------------------------------------------------------------------
void BuildGate(bool is_finish) {
	for (int side = -1; side <= 1; side += 2) {
		double px = side * 0.92;
		// Sturdy stepped timber & stone pedestal base
		SetMat(92, 60, 38, 25, 18, 12, 10.f);
		EmitBox(px - 0.15, 0.0, -0.15, px + 0.15, 0.14, 0.15);
		SetMat(114, 76, 48, 28, 20, 14, 12.f);
		EmitBox(px - 0.12, 0.14, -0.12, px + 0.12, 0.20, 0.12);

		// Smooth 12-segment candy-cane pillars
		for (int s = 0; s < 5; s++) {
			double y0 = 0.20 + s * 0.155;
			double y1 = y0 + 0.155;
			if (s % 2 == 0) SetMat(214, 30, 46, 110, 55, 55, 32.f);
			else SetMat(246, 249, 255, 130, 140, 155, 32.f);
			EmitSmoothCylinder(y0, y1, 0.092, 0.092, 12, px, 0.0, px, 0.0);
		}

		// Smooth golden finial spheres
		SetMat(255, 208, 52, 255, 248, 185, 80.f);
		EmitSmoothSphere(px, 1.05, 0.0, 0.13, 0.115, 0.13, 8, 12);
	}

	// Overhead alpine cedar crossbar beam + puffy rounded snow cushions
	SetMat(98, 62, 36, 25, 18, 12, 12.f);
	EmitBox(-1.02, 0.92, -0.11, 1.02, 1.00, 0.11);
	SetMat(238, 246, 255, 110, 128, 148, 28.f);
	for (int i = -4; i <= 4; i++) {
		EmitSmoothSphere(i * 0.22, 1.02, 0.0, 0.20, 0.055, 0.14, 6, 10);
	}

	// Draped festive pine garland with glowing warm holiday lights across both faces
	for (int i = -5; i <= 5; i++) {
		double u = i / 5.0;
		double gx = u * 0.86;
		double sag = -0.055 * (1.0 - u * u);
		SetMat(22, 98, 54, 25, 42, 30, 14.f);
		EmitSmoothSphere(gx, 0.91 + sag,  0.10, 0.11, 0.068, 0.075, 6, 8);
		EmitSmoothSphere(gx, 0.91 + sag, -0.10, 0.11, 0.068, 0.075, 6, 8);

		if (i % 2 == 0) {
			if ((i / 2) % 2 == 0) SetMat(255, 214, 62, 255, 245, 180, 72.f);
			else                  SetMat(236, 36, 50, 255, 180, 180, 72.f);
			EmitSmoothSphere(gx, 0.88 + sag,  0.155, 0.042, 0.042, 0.042, 6, 8);
			EmitSmoothSphere(gx, 0.88 + sag, -0.155, 0.042, 0.042, 0.042, 6, 8);
		}
	}

	// Overhead banner board
	if (is_finish) {
		const int cols = 8;
		const int rows = 2;
		double bw = 1.68 / cols;
		double bh = 0.22 / rows;
		for (int c = 0; c < cols; c++) {
			for (int r = 0; r < rows; r++) {
				if ((c + r) % 2 == 0) SetMat(246, 249, 255, 120, 125, 135, 24.f);
				else SetMat(18, 24, 38, 60, 65, 80, 24.f);
				double bx0 = -0.84 + c * bw;
				double by0 = 0.68 + r * bh;
				EmitBox(bx0, by0, -0.05, bx0 + bw, by0 + bh, 0.05);
			}
		}
		SetMat(255, 208, 52, 240, 220, 140, 68.f);
		EmitBox(-0.86, 0.65, -0.06, 0.86, 0.68, 0.06);
	} else {
		SetMat(20, 118, 66, 40, 80, 55, 24.f);
		EmitBox(-0.84, 0.68, -0.05, 0.84, 0.90, 0.05);
		SetMat(255, 208, 52, 240, 220, 140, 68.f);
		EmitBox(-0.86, 0.65, -0.06, 0.86, 0.68, 0.06);
		EmitBox(-0.86, 0.88, -0.06, 0.86, 0.91, 0.06);
	}
}

} // anonymous namespace

CModels3D::CModels3D() : initialized(false) {
	for (int i = 0; i < NUM_MODELS_3D; i++)
		lists[i] = 0;
}

CModels3D::~CModels3D() {
	Reset();
}

void CModels3D::Reset() {
	if (initialized) {
		for (int i = 0; i < NUM_MODELS_3D; i++) {
			if (lists[i] != 0) {
				glDeleteLists(lists[i], 1);
				lists[i] = 0;
			}
		}
		initialized = false;
	}
}

// Soft feathered cool alpine shadow disc (y = 0.04 so it sits cleanly above snow)
static void BuildShadowDisc() {
	const int segs = 16;
	glBegin(GL_TRIANGLE_FAN);
	glNormal3f(0.f, 1.f, 0.f);
	glColor4f(0.06f, 0.12f, 0.24f, 0.36f);
	glVertex3f(0.f, 0.04f, 0.f);
	glColor4f(0.06f, 0.12f, 0.24f, 0.0f);
	for (int i = 0; i <= segs; i++) {
		float a = (float)(2.0 * M_PI * i / segs);
		glVertex3f(std::cos(a), 0.04f, std::sin(a));
	}
	glEnd();
}

// Soft glowing golden-cyan collectible halo aura around hovering 3D herrings!
static void BuildHerringAura() {
	const int segs = 20;
	const float cy = 0.56f;
	// Horizontal soft golden-cyan glow disc + two crossed vertical shimmer planes
	for (int plane = 0; plane < 3; plane++) {
		glBegin(GL_TRIANGLE_FAN);
		glColor4f(1.0f, 0.88f, 0.42f, 0.34f);
		glVertex3f(0.f, cy, 0.f);
		glColor4f(0.32f, 0.82f, 1.0f, 0.0f);
		for (int i = 0; i <= segs; i++) {
			float a = (float)(2.0 * M_PI * i / segs);
			float c = std::cos(a), s = std::sin(a);
			if (plane == 0)      glVertex3f(c * 1.15f, cy, s * 1.15f);
			else if (plane == 1) glVertex3f(c * 1.10f, cy + s * 0.78f, 0.f);
			else                 glVertex3f(0.f, cy + s * 0.78f, c * 1.10f);
		}
		glEnd();
	}
}

void CModels3D::BuildAll() {
	for (int i = 0; i < NUM_MODELS_3D; i++) {
		lists[i] = glGenLists(1);
		glNewList(lists[i], GL_COMPILE);
		switch ((TModel3DType)i) {
			case MODEL_SNOWY_PINE:     BuildSnowyPine(); break;
			case MODEL_CHRISTMAS_PINE: BuildChristmasPine(); break;
			case MODEL_SPRUCE_DARK:    BuildSpruceDark(); break;
			case MODEL_SPRUCE_CEDAR:   BuildSpruceCedar(); break;
			case MODEL_BARREN_TREE:    BuildBarrenTree(); break;
			case MODEL_SHRUB:          BuildShrub(); break;
			case MODEL_HERRING:        BuildHerring(); break;
			case MODEL_FLAG:           BuildFlag(); break;
			case MODEL_START_GATE:     BuildGate(false); break;
			case MODEL_FINISH_GATE:    BuildGate(true); break;
			case MODEL_SHADOW_DISC:    BuildShadowDisc(); break;
			case MODEL_HERRING_AURA:   BuildHerringAura(); break;
			default: break;
		}
		glEndList();
	}
	initialized = true;
}

void CModels3D::EnsureBuilt() {
	if (!initialized) BuildAll();
}

TModel3DType CModels3D::ClassifyTree(const std::string& name, std::size_t tree_type_idx) const {
	if (name.find("barren") != std::string::npos) return MODEL_BARREN_TREE;
	if (name.find("shrub") != std::string::npos) return MODEL_SHRUB;
	if (name == "tree2") return MODEL_CHRISTMAS_PINE;
	if (name == "tree3") return MODEL_SPRUCE_DARK;
	if (name == "tree4" || name == "tree5") return MODEL_SPRUCE_CEDAR;
	if ((tree_type_idx % 5) == 1) return MODEL_CHRISTMAS_PINE;
	return MODEL_SNOWY_PINE;
}

bool CModels3D::ClassifyItem(const std::string& name, TModel3DType& out_type) const {
	if (name.find("herring") != std::string::npos) {
		out_type = MODEL_HERRING;
		return true;
	}
	if (name.find("flag") != std::string::npos) {
		out_type = MODEL_FLAG;
		return true;
	}
	if (name.find("start") != std::string::npos) {
		out_type = MODEL_START_GATE;
		return true;
	}
	if (name.find("finish") != std::string::npos) {
		out_type = MODEL_FINISH_GATE;
		return true;
	}
	return false;
}

void CModels3D::Draw(TModel3DType type) {
	EnsureBuilt();
	if (type >= 0 && type < NUM_MODELS_3D && lists[type] != 0) {
		glCallList(lists[type]);
	}
}
