#pragma once
// Generador del cielo del Skybox (portado del SkyboxGen de GatoClient): las seis caras
// de un cubemap en memoria, con los cielos procedurales (atardecer, noche estrellada,
// aurora, galaxia, pastel, colores del tema) o una imagen propia (equirectangular,
// cruz 4:3 / 3:4, tira 6:1 / 1:6 o carpeta con cubemap_0..5) leida con stb_image.
// Caras en el orden del juego: 0 frente, 1 derecha, 2 atras, 3 izquierda, 4 arriba, 5 abajo.
#include <cmath>
#include <cstdint>
#include <vector>
#include <thread>
#include <atomic>
#include <algorithm>
#include <cstring>
#include <string>
#if defined(__linux__)
#include <sys/resource.h>
#include <unistd.h>
#endif

namespace SkyGen {
	// Los hilos del generador corren con prioridad baja: a prioridad normal le
	// quitaban los nucleos al juego y a la GUI mientras armaban el cielo.
	inline void lowerThreadPriority() {
#if defined(__linux__)
		setpriority(PRIO_PROCESS, (id_t)gettid(), 10);
#endif
	}

	// =====================================================================================
	//  Vectores / color
	// =====================================================================================
	struct V3 { float x, y, z; };
	inline V3 operator+(V3 a, V3 b) { return { a.x + b.x, a.y + b.y, a.z + b.z }; }
	inline V3 operator-(V3 a, V3 b) { return { a.x - b.x, a.y - b.y, a.z - b.z }; }
	inline V3 operator*(V3 a, float s) { return { a.x * s, a.y * s, a.z * s }; }
	inline float dot(V3 a, V3 b) { return a.x * b.x + a.y * b.y + a.z * b.z; }
	inline V3 normalize(V3 a) {
		const float l = std::sqrt(dot(a, a));
		return l > 1e-12f ? a * (1.f / l) : V3{ 0.f, 0.f, 1.f };
	}

	struct C3 { float r, g, b; };
	inline C3 operator+(C3 a, C3 b) { return { a.r + b.r, a.g + b.g, a.b + b.b }; }
	inline C3 operator*(C3 a, float s) { return { a.r * s, a.g * s, a.b * s }; }
	inline C3 mix(C3 a, C3 b, float t) { return { a.r + (b.r - a.r) * t, a.g + (b.g - a.g) * t, a.b + (b.b - a.b) * t }; }

	inline float clamp01(float v) { return v < 0.f ? 0.f : (v > 1.f ? 1.f : v); }
	inline float smoothstep(float e0, float e1, float x) {
		const float t = clamp01((x - e0) / (e1 - e0));
		return t * t * (3.f - 2.f * t);
	}

	constexpr float kPi = 3.14159265f;

	// Base de cada cara (convencion del .h) con F = +Z, R = +X, U = +Y:
	// direccion = centro + u * ejeU + v * ejeV, u/v en [-1, 1] (v crece hacia abajo).
	const V3 kCenter[6] = { { 0, 0, 1 }, { 1, 0, 0 }, { 0, 0, -1 }, { -1, 0, 0 }, { 0, 1, 0 }, { 0, -1, 0 } };
	const V3 kAxisU[6]  = { { 1, 0, 0 }, { 0, 0, -1 }, { -1, 0, 0 }, { 0, 0, 1 }, { 1, 0, 0 }, { 1, 0, 0 } };
	const V3 kAxisV[6]  = { { 0, -1, 0 }, { 0, -1, 0 }, { 0, -1, 0 }, { 0, -1, 0 }, { 0, 0, 1 }, { 0, 0, -1 } };

	// =====================================================================================
	//  Ruido (value noise 3D sobre la direccion: sin costuras entre caras)
	// =====================================================================================
	inline uint32_t hash32(uint32_t x) {
		x ^= x >> 16; x *= 0x7feb352du;
		x ^= x >> 15; x *= 0x846ca68bu;
		x ^= x >> 16;
		return x;
	}
	inline uint32_t hash3(int x, int y, int z, uint32_t seed) {
		return hash32((uint32_t)x * 0x8da6b343u ^ hash32((uint32_t)y * 0xd8163841u ^ hash32((uint32_t)z * 0xcb1ab31fu ^ seed)));
	}
	inline float rnd(uint32_t h) { return (float)(h & 0xFFFFFFu) / 16777216.f; }

	float vnoise(V3 p, uint32_t seed) {
		const float fx = std::floor(p.x), fy = std::floor(p.y), fz = std::floor(p.z);
		const int ix = (int)fx, iy = (int)fy, iz = (int)fz;
		float tx = p.x - fx, ty = p.y - fy, tz = p.z - fz;
		tx = tx * tx * (3.f - 2.f * tx);
		ty = ty * ty * (3.f - 2.f * ty);
		tz = tz * tz * (3.f - 2.f * tz);
		// = hash3 de las 8 esquinas, compartiendo los hashes internos (z, y-z): 14 hash32 en vez de 24
		const uint32_t hz0 = hash32((uint32_t)iz * 0xcb1ab31fu ^ seed), hz1 = hash32((uint32_t)(iz + 1) * 0xcb1ab31fu ^ seed);
		const uint32_t ky0 = (uint32_t)iy * 0xd8163841u, ky1 = (uint32_t)(iy + 1) * 0xd8163841u;
		const uint32_t h00 = hash32(ky0 ^ hz0), h10 = hash32(ky1 ^ hz0), h01 = hash32(ky0 ^ hz1), h11 = hash32(ky1 ^ hz1);
		const uint32_t kx0 = (uint32_t)ix * 0x8da6b343u, kx1 = (uint32_t)(ix + 1) * 0x8da6b343u;
		const float c000 = rnd(hash32(kx0 ^ h00)), c100 = rnd(hash32(kx1 ^ h00));
		const float c010 = rnd(hash32(kx0 ^ h10)), c110 = rnd(hash32(kx1 ^ h10));
		const float c001 = rnd(hash32(kx0 ^ h01)), c101 = rnd(hash32(kx1 ^ h01));
		const float c011 = rnd(hash32(kx0 ^ h11)), c111 = rnd(hash32(kx1 ^ h11));
		const float x00 = c000 + (c100 - c000) * tx, x10 = c010 + (c110 - c010) * tx;
		const float x01 = c001 + (c101 - c001) * tx, x11 = c011 + (c111 - c011) * tx;
		const float y0 = x00 + (x10 - x00) * ty, y1 = x01 + (x11 - x01) * ty;
		return y0 + (y1 - y0) * tz;
	}

	float fbm(V3 p, int octaves, uint32_t seed) {
		float sum = 0.f, amp = 0.5f, norm = 0.f;
		for (int i = 0; i < octaves; i++) {
			sum += amp * vnoise(p, seed + (uint32_t)i * 1013u);
			norm += amp;
			p = p * 2.03f + V3{ 17.1f, 9.7f, 31.3f };
			amp *= 0.5f;
		}
		return sum / norm;
	}

	// Una estrella por celda (con probabilidad density), centro proyectado a la esfera
	// y radio en pixeles de la cara: no desaparecen ni pixelean al cambiar la resolucion.
	float starLayer(V3 d, float scale, float density, float pixAngle, float sizeMul, uint32_t seed, float* tint) {
		const V3 p = d * scale;
		const int ix = (int)std::floor(p.x), iy = (int)std::floor(p.y), iz = (int)std::floor(p.z);
		const uint32_t h = hash3(ix, iy, iz, seed);
		if (rnd(h) > density) return 0.f;
		const uint32_t h2 = hash32(h ^ 0x9e3779b9u), h3 = hash32(h2 ^ 0x85ebca6bu), h4 = hash32(h3 ^ 0xc2b2ae35u);
		const V3 c = normalize(V3{ ix + 0.3f + 0.4f * rnd(h2), iy + 0.3f + 0.4f * rnd(h3), iz + 0.3f + 0.4f * rnd(h4) }) * scale;
		const V3 dv = p - c;
		const float bright = 0.15f + 0.85f * std::pow(rnd(hash32(h4)), 6.f); // pocas muy brillantes
		const float radius = (std::min)(scale * pixAngle * sizeMul * (0.7f + bright), 0.28f);
		*tint = rnd(hash32(h4 ^ 0x5bd1e995u));
		return bright * std::exp(-dot(dv, dv) / (radius * radius));
	}

	C3 starsOver(V3 d, float pix, float amount) {
		C3 acc{ 0.f, 0.f, 0.f };
		auto layer = [&](float scale, float density, float size, uint32_t seed, float gain) {
			float tint = 0.f;
			const float s = starLayer(d, scale, density, pix, size, seed, &tint);
			if (s > 0.f)
				acc = acc + mix(C3{ 0.72f, 0.82f, 1.f }, C3{ 1.f, 0.86f, 0.70f }, tint) * (s * gain);
		};
		layer(170.f, 0.30f, 0.9f, 101u, 0.9f);
		layer(70.f, 0.18f, 1.2f, 202u, 1.3f);
		layer(28.f, 0.10f, 1.6f, 303u, 1.8f);
		return acc * amount;
	}

	// =====================================================================================
	//  Cielos procedurales (d normalizada, y = arriba). pix = angulo de un pixel.
	// =====================================================================================
	C3 skySunset(V3 d, float pix) {
		(void)pix;
		const float h = d.y;
		const V3 sun = normalize(V3{ 0.f, 0.07f, 1.f });
		const float sd = dot(d, sun);
		const float toward = clamp01(sd * 0.5f + 0.5f); // 1 hacia el sol, 0 de espaldas

		const C3 zenith{ 0.10f, 0.11f, 0.30f };
		const C3 mid{ 0.42f, 0.26f, 0.52f };
		const C3 horizon = mix(C3{ 0.62f, 0.38f, 0.55f }, C3{ 1.f, 0.50f, 0.24f }, std::pow(toward, 1.5f));

		C3 col;
		if (h >= 0.f) {
			const float t = std::pow(h, 0.55f);
			col = t < 0.3f ? mix(horizon, mid, t / 0.3f) : mix(mid, zenith, (t - 0.3f) / 0.7f);
		}
		else {
			col = mix(horizon, C3{ 0.16f, 0.09f, 0.14f }, smoothstep(0.f, 0.3f, -h));
		}

		// Resplandor + disco solar sumados (con mix el disco quedaba mas oscuro que el halo)
		const float s = (std::max)(sd, 0.f);
		col = col + C3{ 1.f, 0.55f, 0.25f } * (std::pow(s, 12.f) * 0.55f)
		          + C3{ 1.f, 0.80f, 0.55f } * (std::pow(s, 180.f) * 0.9f)
		          + C3{ 1.f, 0.95f, 0.85f } * (smoothstep(0.9990f, 0.9994f, sd) * 2.f);

		// Nubes estiradas en un plano alto, iluminadas desde el lado del sol
		if (h > 0.01f) {
			const float k = 0.9f / (h + 0.08f);
			const float n = fbm(V3{ d.x * k * 0.7f, d.z * k * 2.6f, 3.1f }, 5, 11u);
			const float c = smoothstep(0.52f, 0.72f, n) * smoothstep(0.01f, 0.12f, h) * (1.f - smoothstep(0.35f, 0.75f, h));
			const C3 lit = mix(C3{ 0.55f, 0.28f, 0.42f }, C3{ 1.f, 0.62f, 0.42f }, toward * toward);
			col = mix(col, lit, c * 0.85f);
		}
		return col;
	}

	C3 skyNight(V3 d, float pix) {
		const float h = d.y;
		C3 col = mix(C3{ 0.045f, 0.06f, 0.13f }, C3{ 0.006f, 0.009f, 0.032f }, smoothstep(0.f, 0.55f, (std::max)(h, 0.f)));
		if (h < 0.f)
			col = mix(col, C3{ 0.012f, 0.014f, 0.03f }, smoothstep(0.f, 0.2f, -h));

		// Via lactea: banda sobre un gran circulo con polvo oscuro
		const V3 n = normalize(V3{ 0.35f, 0.70f, 0.62f });
		const float bd = dot(d, n) / 0.20f;
		const float band = std::exp(-bd * bd);
		if (band > 0.01f) {
			const float neb = fbm(d * 4.f, 5, 21u);
			const float dust = fbm(d * 10.f + V3{ 5.f, 1.f, 2.f }, 4, 22u);
			C3 glow = C3{ 0.20f, 0.20f, 0.32f } * (neb * 0.9f) + C3{ 0.30f, 0.16f, 0.28f } * (neb * neb * neb);
			glow = glow * (1.f - 0.75f * smoothstep(0.5f, 0.68f, dust));
			col = col + glow * band;
		}
		col = col + starsOver(d, pix, 1.f + band * 1.5f) * (h < -0.05f ? 0.3f : 1.f);
		col = col + C3{ 0.05f, 0.05f, 0.09f } * std::exp(-std::fabs(h) * 9.f);
		return col;
	}

	C3 skyAurora(V3 d, float pix) {
		const float h = d.y;
		C3 col = mix(C3{ 0.02f, 0.05f, 0.08f }, C3{ 0.004f, 0.008f, 0.025f }, smoothstep(0.f, 0.6f, (std::max)(h, 0.f)));
		if (h < 0.f)
			col = mix(col, C3{ 0.008f, 0.014f, 0.022f }, smoothstep(0.f, 0.2f, -h));
		col = col + starsOver(d, pix, 0.7f) * (0.15f + 0.85f * smoothstep(-0.08f, 0.02f, h));
		if (h > 0.03f) { // por debajo, smoothstep(0.03, 0.12, h) anula las cortinas
			// Cortinas verticales: el rayo atraviesa una capa de altura [1, 8] y en cada
			// altura se mira si el punto del suelo bajo el cae sobre una linea de cortina
			// (ondulada por ruido). Asi las cortinas salen verticales y con perspectiva.
			const C3 green{ 0.12f, 1.f, 0.50f }, violet{ 0.60f, 0.22f, 0.95f };
			C3 acc{ 0.f, 0.f, 0.f };
			constexpr int kSteps = 16;
			constexpr float kTop = 8.f;
			for (int i = 0; i < kSteps; i++) {
				const float alt = 1.f + (kTop - 1.f) * (i + 0.5f) / kSteps;
				const float t = alt / h;
				if (t >= 45.f) break; // t solo crece y desde 45 el aporte es 0
				const float x = d.x * t, z = d.z * t;
				const float w = fbm(V3{ x * 0.06f, z * 0.06f, 1.7f }, 3, 31u);
				const float line = std::sin(z * 0.42f + x * 0.12f + w * 9.f);
				const float curtain = 1.f - smoothstep(0.f, 0.5f, std::fabs(line));
				const float rays = 0.35f + 0.65f * vnoise(V3{ x * 1.2f, z * 1.2f, 5.3f }, 33u);
				const float fall = std::exp(-(alt - 1.f) * 0.35f);
				// lejos (cerca del horizonte) la linea alterna mas rapido que los pixeles: se apaga
				acc = acc + mix(green, violet, (alt - 1.f) / (kTop - 1.f)) * (curtain * rays * fall * (1.f - smoothstep(18.f, 45.f, t)));
			}
			col = col + acc * (0.32f * smoothstep(0.03f, 0.12f, h));
		}
		return col;
	}

	C3 skyGalaxy(V3 d, float pix) {
		const V3 q = d * 2.2f;
		const float warp = fbm(q * 1.4f, 4, 41u);
		const V3 w{ warp, warp, warp };
		const float n = fbm(q + w * 1.8f, 6, 42u);
		const float n2 = fbm(q * 1.7f + V3{ 7.f, 3.f, 1.f } + w, 5, 43u);
		C3 col{ 0.004f, 0.002f, 0.012f };
		col = col + C3{ 0.30f, 0.08f, 0.48f } * smoothstep(0.42f, 0.72f, n);
		const float hot = smoothstep(0.55f, 0.85f, n);
		col = col + C3{ 0.95f, 0.30f, 0.60f } * (hot * hot * 0.7f);
		const float blue = smoothstep(0.50f, 0.80f, n2);
		col = col + C3{ 0.15f, 0.45f, 0.95f } * (blue * blue * blue * 0.6f);
		const float dust = fbm(q * 3.f + V3{ 11.f, 2.f, 5.f }, 4, 44u);
		col = col * (1.f - 0.65f * smoothstep(0.52f, 0.70f, dust));
		col = col + starsOver(d, pix, 1.3f);
		return col;
	}

	C3 softClouds(V3 d, C3 sky, C3 shadow, C3 light, float coverage, uint32_t seed) {
		const float h = d.y;
		if (h <= 0.01f) return sky;
		const float k = 0.5f / (h + 0.1f);
		const V3 p{ d.x * k, 2.3f, d.z * k };
		const float n = fbm(p, 5, seed);
		const float c = smoothstep(0.62f - coverage * 0.14f, 0.70f - coverage * 0.06f, n) * smoothstep(0.02f, 0.18f, h);
		const float shade = fbm(p * 2.f + V3{ 3.f, 0.f, 1.f }, 3, seed + 1u);
		return mix(sky, mix(shadow, light, smoothstep(0.35f, 0.65f, shade)), c * 0.9f);
	}

	C3 skyPastel(V3 d, float pix) {
		(void)pix;
		const float h = d.y;
		const C3 zenith{ 0.52f, 0.60f, 0.98f }, mid{ 0.93f, 0.70f, 0.90f }, horizon{ 1.f, 0.86f, 0.76f };
		C3 col;
		if (h >= 0.f) {
			const float t = std::pow(h, 0.6f);
			col = t < 0.35f ? mix(horizon, mid, t / 0.35f) : mix(mid, zenith, (t - 0.35f) / 0.65f);
		}
		else {
			col = mix(horizon, C3{ 0.82f, 0.70f, 0.86f }, smoothstep(0.f, 0.3f, -h));
		}
		return softClouds(d, col, C3{ 0.86f, 0.78f, 0.95f }, C3{ 1.f, 0.96f, 0.98f }, 1.f, 51u);
	}

	C3 skyTheme(V3 d, float pix, C3 c1, C3 c2) {
		const float h = d.y;
		const C3 zenith = c1 * 0.35f, horizon = mix(c2, C3{ 1.f, 1.f, 1.f }, 0.15f);
		C3 col = h >= 0.f ? mix(horizon, zenith, std::pow(h, 0.5f))
		                  : mix(horizon, c1 * 0.15f, smoothstep(0.f, 0.35f, -h));
		col = col + starsOver(d, pix, 0.6f) * smoothstep(0.2f, 0.7f, h);
		return softClouds(d, col, mix(c1, C3{ 1.f, 1.f, 1.f }, 0.35f) * 0.8f, mix(c2, C3{ 1.f, 1.f, 1.f }, 0.6f), 0.6f, 61u);
	}

	struct Bitmap {
		int w = 0, h = 0;
		std::vector<uint8_t> rgba;
	};
	inline C3 texel(const Bitmap& b, int x, int y) {
		const uint8_t* p = &b.rgba[((size_t)y * b.w + x) * 4];
		return { p[0] / 255.f, p[1] / 255.f, p[2] / 255.f };
	}

	C3 bilinear(const Bitmap& b, float fx, float fy, bool wrapX) {
		const int x0f = (int)std::floor(fx), y0f = (int)std::floor(fy);
		const float tx = fx - x0f, ty = fy - y0f;
		auto cx = [&](int x) { return wrapX ? ((x % b.w) + b.w) % b.w : std::clamp(x, 0, b.w - 1); };
		const int x0 = cx(x0f), x1 = cx(x0f + 1);
		const int y0 = std::clamp(y0f, 0, b.h - 1), y1 = std::clamp(y0f + 1, 0, b.h - 1);
		return mix(mix(texel(b, x0, y0), texel(b, x1, y0), tx), mix(texel(b, x0, y1), texel(b, x1, y1), tx), ty);
	}

	Bitmap crop(const Bitmap& src, int x, int y, int size, bool rotate180) {
		Bitmap out;
		out.w = out.h = size;
		out.rgba.resize((size_t)size * size * 4);
		for (int j = 0; j < size; j++) {
			for (int i = 0; i < size; i++) {
				const int sx = rotate180 ? x + size - 1 - i : x + i;
				const int sy = rotate180 ? y + size - 1 - j : y + j;
				memcpy(&out.rgba[((size_t)j * size + i) * 4], &src.rgba[((size_t)sy * src.w + sx) * 4], 4);
			}
		}
		return out;
	}

	struct ImageSource {
		bool cube = false;
		Bitmap equirect;
		Bitmap faces[6];

		C3 sample(V3 d) const {
			if (!cube) {
				const float lon = std::atan2(d.x, d.z);
				const float lat = std::asin(std::clamp(d.y, -1.f, 1.f));
				return bilinear(equirect, (lon / (2.f * kPi) + 0.5f) * equirect.w - 0.5f,
				                (0.5f - lat / kPi) * equirect.h - 0.5f, true);
			}
			int k = 0;
			float best = -2.f;
			for (int i = 0; i < 6; i++) {
				const float s = dot(d, kCenter[i]);
				if (s > best) { best = s; k = i; }
			}
			const Bitmap& f = faces[k];
			const float u = dot(d, kAxisU[k]) / best, v = dot(d, kAxisV[k]) / best;
			return bilinear(f, (u * 0.5f + 0.5f) * f.w - 0.5f, (v * 0.5f + 0.5f) * f.h - 0.5f, false);
		}
	};

	void rotateFace(std::vector<uint8_t>& px, int size, int turns) {
		turns = ((turns % 4) + 4) % 4;
		if (turns == 0) return;
		std::vector<uint8_t> out(px.size());
		for (int y = 0; y < size; y++) {
			for (int x = 0; x < size; x++) {
				int nx, ny; // giro horario de 90 * turns
				if (turns == 1) { nx = size - 1 - y; ny = x; }
				else if (turns == 2) { nx = size - 1 - x; ny = size - 1 - y; }
				else { nx = y; ny = size - 1 - x; }
				memcpy(&out[((size_t)ny * size + nx) * 4], &px[((size_t)y * size + x) * 4], 4);
			}
		}
		px.swap(out);
	}

	// ---------------------------------------------------------------------------------
	//  Imagen propia con stb_image (png, jpg, bmp)
	// ---------------------------------------------------------------------------------
	inline bool loadBitmap(const std::string& path, Bitmap& out) {
		int w = 0, h = 0, n = 0;
		unsigned char* data = stbi_load(path.c_str(), &w, &h, &n, 4);
		if (!data || w <= 0 || h <= 0) {
			if (data) stbi_image_free(data);
			return false;
		}
		out.w = w;
		out.h = h;
		out.rgba.assign(data, data + (size_t)w * h * 4);
		stbi_image_free(data);
		return true;
	}

	inline bool fileExists(const std::string& path) {
		FILE* f = fopen(path.c_str(), "rb");
		if (!f) return false;
		fclose(f);
		return true;
	}

	inline bool loadImageSource(const std::string& path, bool isDir, ImageSource& src, std::string& err) {
		if (isDir) {
			static const char* exts[] = {".png", ".jpg", ".jpeg", ".bmp"};
			for (int i = 0; i < 6; i++) {
				bool loaded = false;
				for (const char* e : exts) {
					std::string f = path + "/cubemap_" + std::to_string(i) + e;
					if (fileExists(f) && loadBitmap(f, src.faces[i])) {
						loaded = true;
						break;
					}
				}
				if (!loaded) {
					err = "cubemap_" + std::to_string(i);
					return false;
				}
			}
			src.cube = true;
			return true;
		}
		Bitmap img;
		if (!loadBitmap(path, img)) {
			err = path;
			return false;
		}
		const float aspect = (float)img.w / (float)img.h;
		auto isAspect = [&](float a) { return std::fabs(aspect - a) < a * 0.04f; };
		if (isAspect(4.f / 3.f) || isAspect(3.f / 4.f) || isAspect(6.f) || isAspect(1.f / 6.f)) {
			const bool horizCross = isAspect(4.f / 3.f), vertCross = isAspect(3.f / 4.f);
			const int cell = horizCross ? img.w / 4 : vertCross ? img.w / 3 : (isAspect(6.f) ? img.h : img.w);
			struct Cell { int cx, cy; bool rot; };
			Cell cells[6];
			if (horizCross) {
				const Cell c[6] = {{1, 1, false}, {2, 1, false}, {3, 1, false}, {0, 1, false}, {1, 0, false}, {1, 2, false}};
				std::copy(c, c + 6, cells);
			} else if (vertCross) {
				const Cell c[6] = {{1, 1, false}, {2, 1, false}, {1, 3, true}, {0, 1, false}, {1, 0, false}, {1, 2, false}};
				std::copy(c, c + 6, cells);
			} else {
				for (int i = 0; i < 6; i++) cells[i] = isAspect(6.f) ? Cell{i, 0, false} : Cell{0, i, false};
			}
			for (int i = 0; i < 6; i++) src.faces[i] = crop(img, cells[i].cx * cell, cells[i].cy * cell, cell, cells[i].rot);
			src.cube = true;
			return true;
		}
		src.equirect = std::move(img);
		src.cube = false;
		return true;
	}

	enum Source : int { Sunset = 0, StarryNight, Aurora, Galaxy, Pastel, Theme, Image, SourceCount };

	struct Params {
		int source = Sunset;
		std::string imagePath;
		bool imageIsDir = false;
		float rotationDeg = 0.f;
		int faceSize = 1024;
		float brightness = 1.f, saturation = 1.f;
		int topTurns = 0, bottomTurns = 0;
		float theme1[3] = {0.66f, 0.33f, 0.97f};
		float theme2[3] = {0.98f, 0.66f, 0.83f};
		int threads = 0;
	};

	struct Result {
		bool ok = false;
		std::string error;
		float horizon[3] = {0, 0, 0};  // color medio del horizonte (niebla a juego)
		int size = 0;
		std::vector<uint8_t> faces[6];
	};

	// Arma las seis caras en memoria (RGBA8), repartidas por filas entre varios hilos.
	inline void generate(const Params& params, Result& res, const std::atomic<bool>* cancel) {
		const int size = std::clamp(params.faceSize, 64, 4096);
		auto cancelled = [&]() { return cancel && cancel->load(std::memory_order_relaxed); };
		ImageSource image;
		if (params.source == Image && !loadImageSource(params.imagePath, params.imageIsDir, image, res.error)) return;
		const float rot = params.rotationDeg * kPi / 180.f;
		const float cr = std::cos(rot), sr = std::sin(rot);
		const C3 theme1{params.theme1[0], params.theme1[1], params.theme1[2]};
		const C3 theme2{params.theme2[0], params.theme2[1], params.theme2[2]};
		const float pix = 2.f / (float)size;
		const float bright = (std::max)(params.brightness, 0.f);
		const float sat = (std::max)(params.saturation, 0.f);
		const bool supersample = params.source == Image;
		auto skyAt = [&](V3 d) -> C3 {
			d = V3{d.x * cr + d.z * sr, d.y, d.z * cr - d.x * sr};
			switch (params.source) {
				case StarryNight: return skyNight(d, pix);
				case Aurora: return skyAurora(d, pix);
				case Galaxy: return skyGalaxy(d, pix);
				case Pastel: return skyPastel(d, pix);
				case Theme: return skyTheme(d, pix, theme1, theme2);
				case Image: return image.sample(d);
				default: return skySunset(d, pix);
			}
		};
		for (auto& f : res.faces) f.assign((size_t)size * size * 4, 0);
		struct Horizon { double sum[3] = {}; long long count = 0; };
		const int threadCount = params.threads > 0 ? params.threads : (std::max)(1, (int)std::thread::hardware_concurrency() - 2);
		constexpr int kChunkRows = 8;
		const int chunksPerFace = (size + kChunkRows - 1) / kChunkRows;
		std::atomic<int> nextChunk{0};
		std::vector<Horizon> horizons((size_t)threadCount);
		auto renderRows = [&](int k, int y0, int y1, Horizon& hz) {
			std::vector<uint8_t>& px = res.faces[k];
			for (int y = y0; y < y1; y++) {
				const float v = 2.f * (y + 0.5f) / size - 1.f;
				for (int x = 0; x < size; x++) {
					const float u = 2.f * (x + 0.5f) / size - 1.f;
					C3 c;
					if (supersample) {
						c = C3{0.f, 0.f, 0.f};
						for (int s = 0; s < 4; s++) {
							const float du = ((s & 1) ? 0.25f : -0.25f) * 2.f / size;
							const float dv = ((s & 2) ? 0.25f : -0.25f) * 2.f / size;
							c = c + skyAt(normalize(kCenter[k] + kAxisU[k] * (u + du) + kAxisV[k] * (v + dv))) * 0.25f;
						}
					} else {
						c = skyAt(normalize(kCenter[k] + kAxisU[k] * u + kAxisV[k] * v));
					}
					const float lum = 0.2126f * c.r + 0.7152f * c.g + 0.0722f * c.b;
					c = mix(C3{lum, lum, lum}, c, sat) * bright;
					const float dither = (rnd(hash3(x, y, k, 77u)) - 0.5f) / 255.f;
					uint8_t* o = &px[((size_t)y * size + x) * 4];
					o[0] = (uint8_t)(clamp01(c.r + dither) * 255.f + 0.5f);
					o[1] = (uint8_t)(clamp01(c.g + dither) * 255.f + 0.5f);
					o[2] = (uint8_t)(clamp01(c.b + dither) * 255.f + 0.5f);
					o[3] = 255;
					if (k < 4 && std::fabs(v) < 0.06f) {
						hz.sum[0] += o[0]; hz.sum[1] += o[1]; hz.sum[2] += o[2];
						hz.count++;
					}
				}
			}
		};
		{
			std::vector<std::thread> workers;
			for (int t = 0; t < threadCount; t++) {
				workers.emplace_back([&, t]() {
					lowerThreadPriority();
					for (;;) {
						const int chunk = nextChunk.fetch_add(1);
						if (chunk >= 6 * chunksPerFace || cancelled()) return;
						const int k = chunk / chunksPerFace;
						const int y0 = (chunk % chunksPerFace) * kChunkRows;
						renderRows(k, y0, (std::min)(size, y0 + kChunkRows), horizons[(size_t)t]);
					}
				});
			}
			for (auto& w : workers) w.join();
		}
		if (cancelled()) {
			res.error = "cancelado";
			return;
		}
		rotateFace(res.faces[4], size, params.topTurns);
		rotateFace(res.faces[5], size, params.bottomTurns);
		double sum[3] = {0, 0, 0};
		long long count = 0;
		for (const Horizon& h : horizons) {
			for (int i = 0; i < 3; i++) sum[i] += h.sum[i];
			count += h.count;
		}
		for (int i = 0; i < 3; i++) res.horizon[i] = count ? (float)(sum[i] / count / 255.0) : 0.f;
		res.size = size;
		res.ok = true;
	}
}  // namespace SkyGen
