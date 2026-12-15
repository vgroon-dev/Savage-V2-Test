// Galeria de Shaders: renderiza en el host (Mesa) cada relleno y cada estilo
// de contorno de shaders_gatyo.h sobre dos jugadores con forma de Steve, con
// el header real (mismo camino que en el juego: mascara + composicion).
// Deja una imagen PPM por celda en el directorio actual; tools/shaders_gallery.sh
// las junta en hojas PNG con nombre.
#include "shaders_test_stubs.h"

static const int CW = 300, CH = 380;  // celda

static const char* kActorVS = "#version 300 es\nuniform mat4 u_model[4]; uniform mat4 u_proj; uniform mat4 u_view; uniform mat4 Bones[2];\n"
	"in float a_indices; in vec3 a_position; in vec4 a_color0; out vec4 v_col;\n"
	"void main(){ vec4 w = (u_model[0] * Bones[int(a_indices)]) * vec4(a_position,1.0); v_col=a_color0; gl_Position = u_proj * (u_view * vec4(w.xyz,1.0)); }";
static const char* kActorFS = "#version 300 es\nprecision highp float; in vec4 v_col; out vec4 o; void main(){ o=v_col; }";
static const char* kUiVS = "#version 300 es\nuniform mat4 u_modelViewProj; in vec3 a_position; void main(){ gl_Position = u_modelViewProj*vec4(a_position,1.0); }";
static const char* kUiFS = "#version 300 es\nprecision highp float; out vec4 o; void main(){ o=vec4(1,0,0,1); }";
// fondo: cielo con degradado y pasto en cuadros
static const char* kBgVS = "#version 300 es\nvoid main(){ vec2 p = vec2(gl_VertexID == 1 ? 3.0 : -1.0, gl_VertexID == 2 ? 3.0 : -1.0); gl_Position = vec4(p, 0.0, 1.0); }";
static const char* kBgFS = "#version 300 es\nprecision highp float; uniform vec2 u_size; out vec4 o; void main(){\n"
	" vec2 uv = gl_FragCoord.xy / u_size; float hz = 0.36;\n"
	" if (uv.y > hz) { o = vec4(mix(vec3(0.72,0.83,1.0), vec3(0.42,0.60,0.98), (uv.y-hz)/(1.0-hz)), 1.0); return; }\n"
	" vec2 c = floor(gl_FragCoord.xy / vec2(22.0, 9.0 + uv.y * 30.0)); float k = mod(c.x + c.y, 2.0);\n"
	" o = vec4(mix(vec3(0.33,0.55,0.22), vec3(0.37,0.61,0.25), k) * (0.75 + uv.y), 1.0); }";

struct Vtx { float p[3]; float idx; float c[4]; };
static std::vector<Vtx> g_v;
static std::vector<unsigned short> g_i;

// Como en el telefono: el origen del modelo (u_model[0]) va 1.41 bloques arriba
// de los pies (T.y = -0.21 para un jugador a la altura de la camara).
static const float kLift = 1.41f;

// caja en px del modelo (1 px = 1.8 / 32 bloques), sombreada por cara
static void Box(float x0, float y0, float z0, float x1, float y1, float z1, glm::vec3 col) {
	const float s = 1.8f / 32.0f;
	glm::vec3 lo(x0 * s, y0 * s - kLift, z0 * s), hi(x1 * s, y1 * s - kLift, z1 * s);
	struct Face { int axis; float sign; float shade; } faces[6] = {
		{0, 1, 0.80f}, {0, -1, 0.72f}, {1, 1, 1.0f}, {1, -1, 0.5f}, {2, 1, 0.92f}, {2, -1, 0.62f}};
	for (const Face& f : faces) {
		unsigned short base = (unsigned short)g_v.size();
		int a = (f.axis + 1) % 3, b = (f.axis + 2) % 3;
		for (int k = 0; k < 4; k++) {
			glm::vec3 p;
			p[f.axis] = f.sign > 0 ? hi[f.axis] : lo[f.axis];
			p[a] = (k & 1) ? hi[a] : lo[a];
			p[b] = (k & 2) ? hi[b] : lo[b];
			Vtx v = {{p.x, p.y, p.z}, 0.0f, {col.r * f.shade, col.g * f.shade, col.b * f.shade, 1.0f}};
			g_v.push_back(v);
		}
		unsigned short q[6] = {0, 1, 3, 0, 3, 2};
		for (int k = 0; k < 6; k++) g_i.push_back(base + q[k]);
	}
}

static void BuildSteve() {
	glm::vec3 skin(0.80f, 0.58f, 0.44f), shirt(0.0f, 0.64f, 0.66f), pants(0.25f, 0.23f, 0.58f), hair(0.30f, 0.19f, 0.10f), shoe(0.35f, 0.35f, 0.38f);
	Box(-4, 0, -2, 0, 2, 2, shoe);
	Box(0, 0, -2, 4, 2, 2, shoe);
	Box(-4, 2, -2, 0, 12, 2, pants);
	Box(0, 2, -2, 4, 12, 2, pants);
	Box(-4, 12, -2, 4, 24, 2, shirt);
	Box(-8, 20, -2, -4, 24, 2, shirt);
	Box(4, 20, -2, 8, 24, 2, shirt);
	Box(-8, 12, -2, -4, 20, 2, skin);
	Box(4, 12, -2, 8, 20, 2, skin);
	Box(-4, 24, -4, 4, 32, 4, skin);
	Box(-4.3f, 30, -4.3f, 4.3f, 32.4f, 4.3f, hair);
	Box(-4.3f, 26.5f, -4.3f, 4.3f, 30, -1.0f, hair);
	// ojos y boca
	Box(-3, 27, 4, -1, 28, 4.25f, glm::vec3(0.95f));
	Box(-2, 27, 4.1f, -1, 28, 4.3f, glm::vec3(0.25f, 0.25f, 0.65f));
	Box(1, 27, 4, 3, 28, 4.25f, glm::vec3(0.95f));
	Box(1, 27, 4.1f, 2, 28, 4.3f, glm::vec3(0.25f, 0.25f, 0.65f));
	Box(-1.5f, 25, 4, 1.5f, 25.8f, 4.2f, glm::vec3(0.42f, 0.25f, 0.18f));
}

static void WritePpm(const char* name, const unsigned char* px, int w, int h) {
	FILE* f = fopen(name, "wb");
	fprintf(f, "P6\n%d %d\n255\n", w, h);
	for (int y = h - 1; y >= 0; y--)
		for (int x = 0; x < w; x++) fwrite(&px[(y * w + x) * 4], 1, 3, f);
	fclose(f);
}

int main() {
	EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	PFNEGLGETPLATFORMDISPLAYEXTPROC gpd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
	if (gpd) d = gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0);
	eglInitialize(d, 0, 0);
	eglBindAPI(EGL_OPENGL_ES_API);
	EGLint cx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
	EGLContext c = eglCreateContext(d, 0, EGL_NO_CONTEXT, cx);
	eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, c);
	old_glDrawElementsInstanced = (void (*)(unsigned, int, unsigned, const void*, int))glDrawElementsInstanced;
	old_glGetAttribLocation = (int (*)(int, const char*))glGetAttribLocation;
	ShadersInstall();

	GLuint sceneTex, sceneDepth, sceneFbo;
	glGenTextures(1, &sceneTex);
	glBindTexture(GL_TEXTURE_2D, sceneTex);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, CW, CH, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
	glGenRenderbuffers(1, &sceneDepth);
	glBindRenderbuffer(GL_RENDERBUFFER, sceneDepth);
	glRenderbufferStorage(GL_RENDERBUFFER, GL_DEPTH_COMPONENT24, CW, CH);
	glGenFramebuffers(1, &sceneFbo);
	glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);
	glFramebufferRenderbuffer(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_RENDERBUFFER, sceneDepth);

	GLuint actor = mklink(kActorVS, kActorFS), ui = mklink(kUiVS, kUiFS), bg = mklink(kBgVS, kBgFS);
	BuildSteve();
	GLuint vao, vbo, ebo, emptyVao;
	glGenVertexArrays(1, &emptyVao);
	glGenVertexArrays(1, &vao);
	glBindVertexArray(vao);
	glGenBuffers(1, &vbo);
	glBindBuffer(GL_ARRAY_BUFFER, vbo);
	glBufferData(GL_ARRAY_BUFFER, g_v.size() * sizeof(Vtx), g_v.data(), GL_STATIC_DRAW);
	glGenBuffers(1, &ebo);
	glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
	glBufferData(GL_ELEMENT_ARRAY_BUFFER, g_i.size() * 2, g_i.data(), GL_STATIC_DRAW);
	GLint ap = glGetAttribLocation(actor, "a_position"), ai = glGetAttribLocation(actor, "a_indices"), acol = glGetAttribLocation(actor, "a_color0");
	glEnableVertexAttribArray(ap);
	glVertexAttribPointer(ap, 3, GL_FLOAT, 0, sizeof(Vtx), 0);
	glEnableVertexAttribArray(ai);
	glVertexAttribPointer(ai, 1, GL_FLOAT, 0, sizeof(Vtx), (void*)12);
	glEnableVertexAttribArray(acol);
	glVertexAttribPointer(acol, 4, GL_FLOAT, 0, sizeof(Vtx), (void*)16);

	glm::vec3 cam(100.0f, 65.62f, 200.0f);
	glm::vec3 feet[2] = {glm::vec3(99.8f, 64.15f, 197.75f), glm::vec3(101.25f, 64.0f, 192.5f)};
	float yaw[2] = {28.0f, -35.0f};
	LocalPlayer me;
	me.sv[0] = me.sv[3] = cam.x;
	me.sv[1] = me.sv[4] = cam.y;
	me.sv[2] = me.sv[5] = cam.z;
	me.box = {{cam.x - 0.3f, 64.0f, cam.z - 0.3f}, {cam.x + 0.3f, 65.8f, cam.z + 0.3f}};
	Player rivals[2];
	for (int i = 0; i < 2; i++) {
		Player& r = rivals[i];
		r.sv[0] = r.sv[3] = feet[i].x;
		r.sv[1] = r.sv[4] = feet[i].y + 1.62f;
		r.sv[2] = r.sv[5] = feet[i].z;
		r.box = {{feet[i].x - 0.3f, feet[i].y, feet[i].z - 0.3f}, {feet[i].x + 0.3f, feet[i].y + 1.8f, feet[i].z + 0.3f}};
	}
	Level level;
	std::vector<Player*> players = {&me, &rivals[0], &rivals[1]};
	glm::mat4 proj = glm::perspective(glm::radians(70.0f), (float)CW / CH, 0.05f, 300.0f);
	glm::mat4 view(1.0f);
	glm::mat4 bones[2] = {glm::mat4(1.0f), glm::mat4(1.0f)};
	shdWalls = true;
	shdGlow = false;
	static unsigned char px[CW * CH * 4];
	// tiempo base (GALLERY_T): en el telefono el tiempo de los efectos llega a miles de segundos
	const char* tenv = getenv("GALLERY_T");
	double T0 = tenv ? atof(tenv) : 100.0;

	auto render = [&](const char* name, double t) {
		g_fakeNow = t;
		ShadersOnNormalTick(&me, &level, players);
		ShadersOnTerrainFrame(cam, glm::vec3(0.0f), glm::value_ptr(proj));
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
		glViewport(0, 0, CW, CH);
		glDisable(GL_SCISSOR_TEST);
		glDisable(GL_BLEND);
		glDisable(GL_DEPTH_TEST);
		glUseProgram(bg);
		glUniform2f(glGetUniformLocation(bg, "u_size"), (float)CW, (float)CH);
		glBindVertexArray(emptyVao);
		glDrawArrays(GL_TRIANGLES, 0, 3);
		glEnable(GL_DEPTH_TEST);
		glDepthFunc(GL_LESS);
		glDepthMask(GL_TRUE);
		glClear(GL_DEPTH_BUFFER_BIT);
		glUseProgram(actor);
		glBindVertexArray(vao);
		glUniformMatrix4fv(glGetUniformLocation(actor, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
		glUniformMatrix4fv(glGetUniformLocation(actor, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniformMatrix4fv(glGetUniformLocation(actor, "Bones"), 2, GL_FALSE, glm::value_ptr(bones[0]));
		for (int i = 1; i >= 0; i--) {
			glm::mat4 model = glm::rotate(glm::translate(glm::mat4(1.0f), feet[i] + glm::vec3(0.0f, kLift, 0.0f) - cam), glm::radians(yaw[i]), glm::vec3(0, 1, 0));
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(model));
			if (!ShadersOnDraw(GL_TRIANGLES, (GLsizei)g_i.size(), GL_UNSIGNED_SHORT, 0, 1))
				glDrawElementsInstanced(GL_TRIANGLES, (GLsizei)g_i.size(), GL_UNSIGNED_SHORT, 0, 1);
		}
		glUseProgram(ui);
		ShadersOnDraw(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, 1);  // la UI compone
		ShadersOnSwap(d, EGL_NO_SURFACE);
		glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneFbo);
		glReadPixels(0, 0, CW, CH, GL_RGBA, GL_UNSIGNED_BYTE, px);
		WritePpm(name, px, CW, CH);
		GLenum err = glGetError();
		if (err) printf("%s: glGetError 0x%x\n", name, err);
	};

	static const char* kFills[] = {"Solo contorno", "Solido", "Imagen", "Humo azul", "Degradado", "Arcoiris", "Holograma",
		"Galaxia", "Fuego", "Escudo hexagonal", "Brillo interno", "Aurora", "Cromo"};
	static const char* kEdges[] = {"Solido", "Arcoiris", "Degradado", "Neon", "Hormigas", "Electrico", "Fuego", "Doble", "Cometa"};
	char name[128];
	// rellenos con el contorno blanco de siempre
	shdEdgeStyle = 0;
	shdEdgeWidth = 1.5f;
	for (int m = 0; m <= 12; m++) {
		shdMode = m;
		snprintf(name, sizeof name, "relleno_%02d_%s.ppm", m, kFills[m]);
		render(name, T0 + m * 0.37);
	}
	// contornos sin relleno
	shdMode = 0;
	shdEdgeWidth = 2.0f;
	for (int e = 0; e <= 8; e++) {
		shdEdgeStyle = e;
		snprintf(name, sizeof name, "contorno_%d_%s.ppm", e, kEdges[e]);
		render(name, T0 + e * 0.41);
	}
	// combinaciones
	struct Combo { int fill, edge; float width; const char* name; } combos[] = {
		{7, 3, 1.5f, "Galaxia + Neon"}, {6, 5, 1.5f, "Holograma + Electrico"}, {8, 6, 1.5f, "Fuego + Fuego"},
		{9, 8, 1.5f, "Escudo + Cometa"}, {12, 7, 1.5f, "Cromo + Doble"}, {11, 1, 2.0f, "Aurora + Arcoiris"},
		{10, 3, 1.0f, "Brillo interno + Neon"}, {4, 2, 2.0f, "Degradado + Degradado"}};
	for (size_t k = 0; k < sizeof combos / sizeof combos[0]; k++) {
		shdMode = combos[k].fill;
		shdEdgeStyle = combos[k].edge;
		shdEdgeWidth = combos[k].width;
		snprintf(name, sizeof name, "combo_%zu_%s.ppm", k, combos[k].name);
		render(name, T0 + 3.0 + k * 0.53);
	}
	// animacion: 4 tiempos de algunos estilos
	struct Anim { int fill, edge; const char* name; } anims[] = {{6, 0, "Holograma"}, {5, 8, "Arcoiris-Cometa"}, {8, 5, "Fuego-Electrico"}};
	shdEdgeWidth = 1.5f;
	for (size_t k = 0; k < sizeof anims / sizeof anims[0]; k++) {
		shdMode = anims[k].fill;
		shdEdgeStyle = anims[k].edge;
		for (int f = 0; f < 4; f++) {
			snprintf(name, sizeof name, "anim_%zu_%s_t%d.ppm", k, anims[k].name, f);
			render(name, T0 + 100.0 + f * 0.6);
		}
	}
	// de cerca: el jugador ocupa la pantalla (y con la caja cruzando la camara)
	{
		glm::vec3 saved = feet[0];
		struct Near { int fill; const char* name; } nears[] = {{7, "Galaxia"}, {8, "Fuego"}, {12, "Cromo"}, {9, "Escudo"}};
		float dists[] = {1.5f, 0.9f, 0.55f};
		shdEdgeStyle = 0;
		shdEdgeWidth = 1.5f;
		for (size_t k = 0; k < sizeof nears / sizeof nears[0]; k++)
			for (int j = 0; j < 3; j++) {
				shdMode = nears[k].fill;
				feet[0] = glm::vec3(cam.x - 0.1f, saved.y + 0.25f, cam.z - dists[j]);
				snprintf(name, sizeof name, "cerca_%zu_%s_%.2f.ppm", k, nears[k].name, dists[j]);
				render(name, T0 + 7.0 + k);
			}
		feet[0] = saved;
	}
	printf("listo\n");
	return 0;
}
