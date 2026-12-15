// Prueba en el host de shaders_gatyo.h (el header real, con stubs de Gatyo)
// sobre EGL surfaceless + GLES 3 de Mesa. Comprueba:
//  1. un dibujo de actor sobre un rival se copia a la mascara, un mob lejos no;
//     la UI compone; el estado GL queda igual despues de cada paso;
//  2. sin "a traves de paredes" la mascara usa la profundidad del FBO del
//     juego (el contorno no aparece detras de la pared) y el cambio de
//     framebuffer compone;
//  3. una sesion abierta al final del frame se compone sin errores GL;
//  4. un bloque en la mano del rival (material tipo MeshFallback, CurrentColor)
//     a 0.8 bloques del cuerpo entra a la mascara;
//  5. un item instanciado (matriz en i_data1..3 desde un vertex buffer): el
//     primer frame registra el buffer, desde el segundo entra;
//  6. tu brazo pegado a la camara: el mundo se compone antes (disparo mano) y
//     la mano se compone antes de la UI con su propia sesion;
//  7. la vista de la mano con otro FOV (lejos de la camara); el item en la
//     mano como lo dibuja el juego (programa sin marcas, mismo FOV, 1.07
//     bloques, opaco) y lo mismo en la mano de un rival; la interfaz con
//     proyeccion ortografica (con u_model y solo con HudOpacity, con y sin la
//     opcion Interfaz) y el diagnostico de un frame;
//  8. cada relleno y cada estilo de contorno con y sin el mapa de bloques: la
//     misma imagen, sin errores GL y con el estado GL igual;
//  9. si el shader con estilos no compila, el de la build 168 compone igual;
// 10. el origen del modelo como en el telefono (1.41 bloques sobre los pies):
//     el recorte llega a los pies y el degradado no se corta en el cuerpo.
// Uso: bash tools/test_shaders.sh
#include "shaders_test_stubs.h"
#define W 480
#define H 360
// como el Actor del juego: u_model[0] * Bones[a_indices], u_proj, u_view
static const char* kActorVS = "#version 300 es\nuniform mat4 u_model[4]; uniform mat4 u_proj; uniform mat4 u_view; uniform mat4 Bones[2];\n"
	"in float a_indices; in vec3 a_position; in vec4 a_color0; out vec4 v_col;\n"
	"void main(){ vec4 w = (u_model[0] * Bones[int(a_indices)]) * vec4(a_position,1.0); v_col=a_color0; gl_Position = u_proj * (u_view * vec4(w.xyz,1.0)); }";
static const char* kActorFS = "#version 300 es\nprecision highp float; in vec4 v_col; out vec4 o; void main(){ o=v_col; }";
static const char* kUiVS = "#version 300 es\nuniform mat4 u_modelViewProj; in vec3 a_position; void main(){ gl_Position = u_modelViewProj*vec4(a_position,1.0); }";
static const char* kUiFS = "#version 300 es\nprecision highp float; out vec4 o; void main(){ o=vec4(1,0,0,1); }";

struct GlState {
	GLint program, vao, arrayBuf, elemBuf, active, tex2d0, tex2d1, tex2d3, sampler0, sampler1, drawFbo, readFbo, rb, viewport[4], scissorBox[4];
	GLint srcRgb, dstRgb, srcA, dstA, eqRgb, eqA, depthFunc, stencilFunc, cullMode, frontFace, unpackBuf;
	GLboolean blend, depthTest, depthMask, cull, stencil, scissor, a2c, poly, colorMask[4];
	GLfloat clearColor[4], clearDepth, blendColor[4], depthRange[2];
};
static GlState Capture() {
	GlState s; memset(&s, 0, sizeof s);
	glGetIntegerv(GL_CURRENT_PROGRAM, &s.program); glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &s.vao);
	glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &s.arrayBuf); glGetIntegerv(GL_ELEMENT_ARRAY_BUFFER_BINDING, &s.elemBuf);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &s.active);
	GLint act; glGetIntegerv(GL_ACTIVE_TEXTURE, &act);
	glActiveTexture(GL_TEXTURE0); glGetIntegerv(GL_TEXTURE_BINDING_2D, &s.tex2d0); glGetIntegerv(GL_SAMPLER_BINDING, &s.sampler0);
	glActiveTexture(GL_TEXTURE1); glGetIntegerv(GL_TEXTURE_BINDING_2D, &s.tex2d1); glGetIntegerv(GL_SAMPLER_BINDING, &s.sampler1);
	glActiveTexture(GL_TEXTURE3); glGetIntegerv(GL_TEXTURE_BINDING_2D, &s.tex2d3);
	glActiveTexture(act);
	glGetIntegerv(GL_DRAW_FRAMEBUFFER_BINDING, &s.drawFbo); glGetIntegerv(GL_READ_FRAMEBUFFER_BINDING, &s.readFbo);
	glGetIntegerv(GL_RENDERBUFFER_BINDING, &s.rb); glGetIntegerv(GL_VIEWPORT, s.viewport); glGetIntegerv(GL_SCISSOR_BOX, s.scissorBox);
	glGetIntegerv(GL_BLEND_SRC_RGB, &s.srcRgb); glGetIntegerv(GL_BLEND_DST_RGB, &s.dstRgb); glGetIntegerv(GL_BLEND_SRC_ALPHA, &s.srcA);
	glGetIntegerv(GL_BLEND_DST_ALPHA, &s.dstA); glGetIntegerv(GL_BLEND_EQUATION_RGB, &s.eqRgb); glGetIntegerv(GL_BLEND_EQUATION_ALPHA, &s.eqA);
	glGetIntegerv(GL_DEPTH_FUNC, &s.depthFunc); glGetIntegerv(GL_STENCIL_FUNC, &s.stencilFunc); glGetIntegerv(GL_CULL_FACE_MODE, &s.cullMode);
	glGetIntegerv(GL_FRONT_FACE, &s.frontFace); glGetIntegerv(GL_PIXEL_UNPACK_BUFFER_BINDING, &s.unpackBuf);
	s.blend = glIsEnabled(GL_BLEND); s.depthTest = glIsEnabled(GL_DEPTH_TEST); s.cull = glIsEnabled(GL_CULL_FACE);
	s.stencil = glIsEnabled(GL_STENCIL_TEST); s.scissor = glIsEnabled(GL_SCISSOR_TEST); s.a2c = glIsEnabled(GL_SAMPLE_ALPHA_TO_COVERAGE);
	s.poly = glIsEnabled(GL_POLYGON_OFFSET_FILL);
	glGetBooleanv(GL_DEPTH_WRITEMASK, &s.depthMask); glGetBooleanv(GL_COLOR_WRITEMASK, s.colorMask);
	glGetFloatv(GL_COLOR_CLEAR_VALUE, s.clearColor); glGetFloatv(GL_DEPTH_CLEAR_VALUE, &s.clearDepth);
	glGetFloatv(GL_BLEND_COLOR, s.blendColor); glGetFloatv(GL_DEPTH_RANGE, s.depthRange);
	return s;
}
static int Compare(const GlState& a, const GlState& b, const char* when) {
	if (memcmp(&a, &b, sizeof a) == 0) { printf("estado GL igual %s: OK\n", when); return 0; }
	const GLint* x = (const GLint*)&a; const GLint* y = (const GLint*)&b;
	for (size_t i = 0; i < sizeof a / 4; i++) if (x[i] != y[i]) printf("  DIFERENTE %s: palabra %zu %d -> %d\n", when, i, x[i], y[i]);
	return 1;
}
int main() {
	EGLDisplay d = eglGetDisplay(EGL_DEFAULT_DISPLAY);
	PFNEGLGETPLATFORMDISPLAYEXTPROC gpd = (PFNEGLGETPLATFORMDISPLAYEXTPROC)eglGetProcAddress("eglGetPlatformDisplayEXT");
	if (gpd) d = gpd(EGL_PLATFORM_SURFACELESS_MESA, EGL_DEFAULT_DISPLAY, 0);
	eglInitialize(d, 0, 0); eglBindAPI(EGL_OPENGL_ES_API);
	EGLint cx[] = {EGL_CONTEXT_MAJOR_VERSION, 3, EGL_NONE};
	EGLContext c = eglCreateContext(d, 0, EGL_NO_CONTEXT, cx);
	eglMakeCurrent(d, EGL_NO_SURFACE, EGL_NO_SURFACE, c);
	old_glDrawElementsInstanced = (void (*)(unsigned, int, unsigned, const void*, int))glDrawElementsInstanced;
	old_glGetAttribLocation = (int (*)(int, const char*))glGetAttribLocation;
	ShadersInstall();
	int fails = 0;

	// framebuffer del "mundo" (textura + depth24 en textura, como bgfx)
	GLuint sceneTex, sceneDepth, sceneFbo;
	glGenTextures(1, &sceneTex); glBindTexture(GL_TEXTURE_2D, sceneTex); glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, W, H, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
	glGenTextures(1, &sceneDepth); glBindTexture(GL_TEXTURE_2D, sceneDepth);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_DEPTH_COMPONENT24, W, H, 0, GL_DEPTH_COMPONENT, GL_UNSIGNED_INT, 0);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST); glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
	glGenFramebuffers(1, &sceneFbo); glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, sceneTex, 0);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_DEPTH_ATTACHMENT, GL_TEXTURE_2D, sceneDepth, 0);
	printf("fbo del mundo: 0x%x\n", glCheckFramebufferStatus(GL_FRAMEBUFFER));

	GLuint actor = mklink(kActorVS, kActorFS), ui = mklink(kUiVS, kUiFS);
	// caja de 0.6 x 1.8 (jugador) con los pies en el origen del modelo
	float v[8][8]; int k = 0;
	for (int i = 0; i < 8; i++) { v[i][0] = (i & 1) ? 0.3f : -0.3f; v[i][1] = (i & 2) ? 1.8f : 0.0f; v[i][2] = (i & 4) ? 0.3f : -0.3f;
		v[i][3] = 0; v[i][4] = 0.85f; v[i][5] = 0.6f; v[i][6] = 0.5f; v[i][7] = 1; }
	unsigned short idx[36] = {0,1,3,0,3,2, 4,6,7,4,7,5, 0,4,5,0,5,1, 2,3,7,2,7,6, 0,2,6,0,6,4, 1,5,7,1,7,3};
	GLuint vao, vbo, ebo; glGenVertexArrays(1, &vao); glBindVertexArray(vao);
	glGenBuffers(1, &vbo); glBindBuffer(GL_ARRAY_BUFFER, vbo); glBufferData(GL_ARRAY_BUFFER, sizeof v, v, GL_STATIC_DRAW);
	glGenBuffers(1, &ebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof idx, idx, GL_STATIC_DRAW);
	GLint ap = glGetAttribLocation(actor, "a_position"), ai = glGetAttribLocation(actor, "a_indices"), acol = glGetAttribLocation(actor, "a_color0");
	glEnableVertexAttribArray(ap); glVertexAttribPointer(ap, 3, GL_FLOAT, 0, 32, 0);
	glEnableVertexAttribArray(ai); glVertexAttribPointer(ai, 1, GL_FLOAT, 0, 32, (void*)12);
	glEnableVertexAttribArray(acol); glVertexAttribPointer(acol, 4, GL_FLOAT, 0, 32, (void*)16);
	printf("actor: a_indices %d\n", ai);

	// mundo: camara en (100, 65.62, 200) mirando a -Z; rival a 4 bloques adelante
	glm::vec3 cam(100.0f, 65.62f, 200.0f);
	glm::vec3 rivalFeet(100.2f, 64.0f, 196.0f);
	LocalPlayer me; me.sv[0] = cam.x; me.sv[1] = cam.y; me.sv[2] = cam.z; me.sv[3] = cam.x; me.sv[4] = cam.y; me.sv[5] = cam.z;
	me.box = {{cam.x - 0.3f, 64.0f, cam.z - 0.3f}, {cam.x + 0.3f, 65.8f, cam.z + 0.3f}};
	Player rival; rival.sv[0] = rivalFeet.x; rival.sv[1] = rivalFeet.y + 1.62f; rival.sv[2] = rivalFeet.z;
	rival.sv[3] = rivalFeet.x - 0.1f; rival.sv[4] = rivalFeet.y + 1.62f; rival.sv[5] = rivalFeet.z;
	rival.box = {{rivalFeet.x - 0.3f, rivalFeet.y, rivalFeet.z - 0.3f}, {rivalFeet.x + 0.3f, rivalFeet.y + 1.8f, rivalFeet.z + 0.3f}};
	Level level; std::vector<Player*> players = {&me, &rival};
	shdGlow = true; shdMode = 1;
	ShadersOnNormalTick(&me, &level, players);
	printf("objetivos publicados: %d\n", g_shPubCount.load());
	ShadersOnTerrainFrame(cam, glm::vec3(0.0f), nullptr);
	g_shCamStamp = GatyoNow();

	glm::mat4 proj = glm::perspective(glm::radians(70.0f), (float)W / H, 0.05f, 300.0f);
	glm::mat4 view = glm::mat4(1.0f);  // camara en el origen de render mirando a -Z
	glm::mat4 model = glm::translate(glm::mat4(1.0f), rivalFeet - cam);  // como el juego: relativo a la camara
	glm::mat4 bones[2] = {glm::mat4(1.0f), glm::mat4(1.0f)};

	// estado "raro" del juego antes del dibujo
	glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
	glViewport(0, 0, W, H);
	glClearColor(0.45f, 0.65f, 0.95f, 1.0f); glClearDepthf(1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
	glClearColor(0.1f, 0.2f, 0.3f, 0.4f); glClearDepthf(0.75f);
	glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS); glDepthMask(GL_TRUE);
	glEnable(GL_CULL_FACE); glCullFace(GL_FRONT); glFrontFace(GL_CW);
	glEnable(GL_SCISSOR_TEST); glScissor(0, 0, W, H);
	glEnable(GL_STENCIL_TEST); glStencilFunc(GL_ALWAYS, 0, 0xff);
	glBlendFuncSeparate(GL_ONE, GL_ZERO, GL_ONE, GL_ZERO); glDisable(GL_BLEND);
	glBlendColor(0.1f, 0.2f, 0.3f, 0.4f);
	GLuint gameTex; glGenTextures(1, &gameTex); glActiveTexture(GL_TEXTURE3); glBindTexture(GL_TEXTURE_2D, gameTex);
	glActiveTexture(GL_TEXTURE0); glBindTexture(GL_TEXTURE_2D, gameTex);
	// la unidad 1 tambien la usa la composicion (mapa de bloques): el juego deja algo puesto
	GLuint gameSampler; glGenSamplers(1, &gameSampler);
	glActiveTexture(GL_TEXTURE1); glBindTexture(GL_TEXTURE_2D, gameTex); glBindSampler(1, gameSampler);
	glActiveTexture(GL_TEXTURE3);
	glDisable(GL_CULL_FACE);  // la caja es cerrada; sin cull para que se vea
	glUseProgram(actor);
	glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(model));
	glUniformMatrix4fv(glGetUniformLocation(actor, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
	glUniformMatrix4fv(glGetUniformLocation(actor, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
	glUniformMatrix4fv(glGetUniformLocation(actor, "Bones"), 2, GL_FALSE, glm::value_ptr(bones[0]));
	glBindVertexArray(vao);

	GlState before = Capture();
	bool handled = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
	printf("dibujo del rival manejado por Shaders: %s, sesion activa %d dibujos %d rect %.0f,%.0f-%.0f,%.0f full %d\n", handled ? "si" : "NO",
		g_shSess.active, g_shSess.draws, g_shSess.rect[0], g_shSess.rect[1], g_shSess.rect[2], g_shSess.rect[3], g_shSess.full);
	if (!handled) fails++;
	fails += Compare(before, Capture(), "despues de la copia a la mascara");

	// un mob lejos: no coincide
	glm::mat4 far = glm::translate(glm::mat4(1.0f), glm::vec3(5.0f, -1.6f, -9.0f));
	glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(far));
	bool handled2 = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
	printf("mob lejos manejado: %s (esperado no)\n", handled2 ? "SI" : "no");
	if (handled2) fails++;
	if (!handled2) glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);

	// la UI: dispara la composicion
	glUseProgram(ui);
	before = Capture();
	bool handled3 = ShadersOnDraw(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, 1);
	printf("UI manejada: %s, sesion activa despues: %d, ultimo disparo %d (1 = UI)\n", handled3 ? "SI" : "no", g_shSess.active, g_shLastTrigger.load());
	if (handled3 || g_shSess.active || g_shLastTrigger.load() != SH_TRIG_UI) fails++;
	fails += Compare(before, Capture(), "despues de la composicion");
	GLenum err = glGetError(); printf("glGetError: 0x%x\n", err); if (err) fails++;

	// lectura del resultado
	static unsigned char px[W * H * 4];
	glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneFbo);
	glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, px);
	FILE* f = fopen("shaders_1.ppm", "wb"); fprintf(f, "P6\n%d %d\n255\n", W, H);
	for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&px[(y * W + x) * 4], 1, 3, f);
	fclose(f);
	// contorno blanco: algun pixel casi blanco
	int white = 0; for (int i = 0; i < W * H; i++) if (px[i*4] > 235 && px[i*4+1] > 235 && px[i*4+2] > 235) white++;
	printf("pixeles de contorno (blancos): %d\n", white); if (white < 50) fails++;


	// ---- 2: sin "a traves de paredes", pared adelante de la mitad derecha, cierre por cambio de framebuffer
	{
		shdWalls = false; shdGlow = false; shdMode = 0;
		static const char* kWallVS = "#version 300 es\nuniform mat4 u_model[4]; uniform mat4 u_proj; uniform mat4 u_view; in vec3 a_position;\n"
			"void main(){ gl_Position = u_proj * (u_view * (u_model[0] * vec4(a_position,1.0))); }";
		static const char* kWallFS = "#version 300 es\nprecision highp float; out vec4 o; void main(){ o=vec4(0.45,0.42,0.38,1.0); }";
		GLuint wall = mklink(kWallVS, kWallFS);
		float wv[4][3] = {{0.25f, -2.0f, -3.0f}, {3.0f, -2.0f, -3.0f}, {0.25f, 2.0f, -3.0f}, {3.0f, 2.0f, -3.0f}};
		unsigned short wi[6] = {0, 1, 2, 2, 1, 3};
		GLuint wvao, wvbo, webo; glGenVertexArrays(1, &wvao); glBindVertexArray(wvao);
		glGenBuffers(1, &wvbo); glBindBuffer(GL_ARRAY_BUFFER, wvbo); glBufferData(GL_ARRAY_BUFFER, sizeof wv, wv, GL_STATIC_DRAW);
		glGenBuffers(1, &webo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, webo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof wi, wi, GL_STATIC_DRAW);
		GLint wp = glGetAttribLocation(wall, "a_position"); glEnableVertexAttribArray(wp); glVertexAttribPointer(wp, 3, GL_FLOAT, 0, 12, 0);
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo); glViewport(0, 0, W, H);
		glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST);
		glClearColor(0.45f, 0.65f, 0.95f, 1.0f); glClearDepthf(1.0f); glDepthMask(GL_TRUE); glColorMask(1,1,1,1);
		glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
		glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS);
		glUseProgram(wall);
		glm::mat4 id(1.0f);
		glUniformMatrix4fv(glGetUniformLocation(wall, "u_model"), 1, GL_FALSE, glm::value_ptr(id));
		glUniformMatrix4fv(glGetUniformLocation(wall, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
		glUniformMatrix4fv(glGetUniformLocation(wall, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
		bool wh = ShadersOnDraw(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, 1);  // programa de mundo: no se toca
		if (wh) { printf("pared manejada: MAL\n"); fails++; }
		glDrawElementsInstanced(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, 1);
		glUseProgram(actor); glBindVertexArray(vao);
		glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(model));
		g_fakeNow += 0.02; ShadersOnNormalTick(&me, &level, players); g_shCamStamp = GatyoNow();
		GlState b2 = Capture();
		bool h = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		printf("[2] rival manejado %s, ocluido %d (profundidad del juego %s)\n", h ? "si" : "NO", g_shSess.occluded, g_shOccOk ? "ok" : "no");
		if (!h || !g_shSess.occluded) fails++;
		fails += Compare(b2, Capture(), "[2] despues de la copia ocluida");
		GlState b3 = Capture();
		new_glBindFramebuffer(GL_FRAMEBUFFER, 0);  // el juego cambia de framebuffer (por el hook): se compone antes
		printf("[2] disparo %d (3 = framebuffer), sesion %d\n", g_shLastTrigger.load(), g_shSess.active);
		if (g_shLastTrigger.load() != SH_TRIG_FBO || g_shSess.active) fails++;
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
		fails += Compare(b3, Capture(), "[2] despues de componer al cambiar de framebuffer");
		static unsigned char p2[W * H * 4];
		glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneFbo); glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, p2);
		// la pared empieza en x de pantalla de 0.25/3 bloques
		glm::vec4 c = proj * glm::vec4(0.25f, 0.0f, -3.0f, 1.0f); int wallX = (int)((c.x / c.w * 0.5f + 0.5f) * W);
		int left = 0, right = 0;
		for (int y = 0; y < H; y++) for (int x = 0; x < W; x++) { unsigned char* q = &p2[(y * W + x) * 4];
			if (q[0] > 235 && q[1] > 235 && q[2] > 235) { if (x < wallX - 2) left++; else if (x > wallX + 2) right++; } }
		printf("[2] contorno a la izquierda de la pared %d, detras de la pared %d (pared en x=%d)\n", left, right, wallX);
		if (left < 50 || right > 5) fails++;
		FILE* f2 = fopen("shaders_2.ppm", "wb"); fprintf(f2, "P6\n%d %d\n255\n", W, H);
		for (int y = H - 1; y >= 0; y--) for (int x = 0; x < W; x++) fwrite(&p2[(y * W + x) * 4], 1, 3, f2);
		fclose(f2);
		err = glGetError(); printf("[2] glGetError 0x%x\n", err); if (err) fails++;
	}
	// ---- 3: sesion abierta al final del frame con la ventana puesta: respaldo estirado (sin crash ni error)
	{
		shdWalls = true;
		glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo); glViewport(0, 0, W, H);
		g_fakeNow += 0.02; ShadersOnNormalTick(&me, &level, players); g_shCamStamp = GatyoNow();
		bool h = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		g_shSess.fbo = sceneFbo;
		ShadersOnSwap(d, EGL_NO_SURFACE);  // sigue en el fbo de la sesion: compone ahi
		printf("[3] manejado %s, disparo %d (5 = fin de frame), sesion %d\n", h ? "si" : "NO", g_shLastTrigger.load(), g_shSess.active);
		if (!h || g_shLastTrigger.load() != SH_TRIG_SWAP || g_shSess.active) fails++;
		err = glGetError(); printf("[3] glGetError 0x%x\n", err); if (err) fails++;
	}

	// ---- 4-6: manos e items
	{
		shdWalls = true; shdMode = 1; shdHands = true;
		static const char* kMeshVS = "#version 300 es\nuniform mat4 u_model[4]; uniform mat4 u_proj; uniform mat4 u_view; in vec3 a_position;\n"
			"void main(){ gl_Position = u_proj * (u_view * (u_model[0] * vec4(a_position,1.0))); }";
		static const char* kMeshFS = "#version 300 es\nprecision highp float; uniform vec4 CurrentColor; out vec4 o; void main(){ o=CurrentColor; }";
		static const char* kInstVS = "#version 300 es\nuniform mat4 u_proj; uniform mat4 u_view; in vec3 a_position; in vec4 i_data1; in vec4 i_data2; in vec4 i_data3;\n"
			"void main(){ mat4 m; m[0]=vec4(i_data1.x,i_data2.x,i_data3.x,0.0); m[1]=vec4(i_data1.y,i_data2.y,i_data3.y,0.0);\n"
			" m[2]=vec4(i_data1.z,i_data2.z,i_data3.z,0.0); m[3]=vec4(i_data1.w,i_data2.w,i_data3.w,1.0);\n"
			" gl_Position = u_proj * (u_view * (m * vec4(a_position,1.0))); }";
		static const char* kInstFS = "#version 300 es\nprecision highp float; uniform vec4 MultiplicativeTintColor; out vec4 o; void main(){ o=MultiplicativeTintColor; }";
		GLuint mesh = mklink(kMeshVS, kMeshFS), inst = mklink(kInstVS, kInstFS);
		// cubo chico de 0.25 (el bloque en la mano)
		float cv[8][3]; for (int i = 0; i < 8; i++) { cv[i][0] = (i & 1) ? 0.125f : -0.125f; cv[i][1] = (i & 2) ? 0.125f : -0.125f; cv[i][2] = (i & 4) ? 0.125f : -0.125f; }
		GLuint cvao, cvbo, cebo; glGenVertexArrays(1, &cvao); glBindVertexArray(cvao);
		glGenBuffers(1, &cvbo); glBindBuffer(GL_ARRAY_BUFFER, cvbo); glBufferData(GL_ARRAY_BUFFER, sizeof cv, cv, GL_STATIC_DRAW);
		glGenBuffers(1, &cebo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cebo); glBufferData(GL_ELEMENT_ARRAY_BUFFER, sizeof idx, idx, GL_STATIC_DRAW);
		GLint mp = glGetAttribLocation(mesh, "a_position"); glEnableVertexAttribArray(mp); glVertexAttribPointer(mp, 3, GL_FLOAT, 0, 12, 0);
		// el mismo cubo con instancias: VAO aparte con i_data1..3 desde un buffer (divisor 1)
		GLuint ivao; glGenVertexArrays(1, &ivao); glBindVertexArray(ivao);
		glBindBuffer(GL_ARRAY_BUFFER, cvbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cebo);
		GLint ip = glGetAttribLocation(inst, "a_position"); glEnableVertexAttribArray(ip); glVertexAttribPointer(ip, 3, GL_FLOAT, 0, 12, 0);
		GLuint ibuf; glGenBuffers(1, &ibuf); glBindBuffer(GL_ARRAY_BUFFER, ibuf); glBufferData(GL_ARRAY_BUFFER, 4096, 0, GL_DYNAMIC_DRAW);
		const size_t instOffset = 1024;  // como el buffer transitorio: los datos van en un desplazamiento
		for (int k = 0; k < 3; k++) {
			GLint loc = glGetAttribLocation(inst, k == 0 ? "i_data1" : k == 1 ? "i_data2" : "i_data3");
			glEnableVertexAttribArray(loc); glVertexAttribPointer(loc, 4, GL_FLOAT, 0, 48, (void*)(instOffset + 16 * k)); glVertexAttribDivisor(loc, 1);
		}
		glm::vec3 itemPos = rivalFeet - cam + glm::vec3(0.8f, 1.0f, 0.1f);  // en la mano, 0.8 al costado
		auto uploadInstance = [&](glm::vec3 p) {
			float rows[12] = {1, 0, 0, p.x, 0, 1, 0, p.y, 0, 0, 1, p.z};
			glBindBuffer(GL_ARRAY_BUFFER, ibuf);
			new_glBufferSubData(GL_ARRAY_BUFFER, instOffset, sizeof rows, rows);  // la subida del juego pasa por el hook
		};
		auto frameStart = [&]() {
			g_fakeNow += 0.02; ShadersOnNormalTick(&me, &level, players); ShadersOnTerrainFrame(cam, glm::vec3(0.0f), glm::value_ptr(proj));
			glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo); glViewport(0, 0, W, H);
			glClearColor(0.45f, 0.65f, 0.95f, 1.0f); glClearDepthf(1.0f); glDepthMask(GL_TRUE); glColorMask(1,1,1,1);
			glDisable(GL_SCISSOR_TEST); glDisable(GL_STENCIL_TEST); glDisable(GL_BLEND);
			glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT); glEnable(GL_DEPTH_TEST); glDepthFunc(GL_LESS);
		};
		auto uiDraw = [&]() { glUseProgram(ui); return ShadersOnDraw(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, 1); };

		// 4: bloque en la mano (MeshFallback)
		frameStart();
		glUseProgram(mesh); glBindVertexArray(cvao);
		glm::mat4 itemModel = glm::translate(glm::mat4(1.0f), itemPos);
		glUniformMatrix4fv(glGetUniformLocation(mesh, "u_model"), 1, GL_FALSE, glm::value_ptr(itemModel));
		glUniformMatrix4fv(glGetUniformLocation(mesh, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
		glUniformMatrix4fv(glGetUniformLocation(mesh, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniform4f(glGetUniformLocation(mesh, "CurrentColor"), 0.2f, 0.1f, 0.3f, 1.0f);
		GlState b4 = Capture();
		bool h4 = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		printf("[4] bloque en la mano (MeshFallback) manejado: %s\n", h4 ? "si" : "NO");
		if (!h4) fails++;
		fails += Compare(b4, Capture(), "[4] despues del bloque en la mano");
		uiDraw();

		// 5: item instanciado; primer frame registra el buffer, el segundo entra
		glUseProgram(inst); glBindVertexArray(ivao);
		glUniformMatrix4fv(glGetUniformLocation(inst, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
		glUniformMatrix4fv(glGetUniformLocation(inst, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
		glUniform4f(glGetUniformLocation(inst, "MultiplicativeTintColor"), 0.3f, 0.3f, 0.3f, 1.0f);
		frameStart(); uploadInstance(itemPos);
		glUseProgram(inst); glBindVertexArray(ivao);
		bool h5a = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		if (!h5a) glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		uiDraw();
		ShadersOnSwap(d, EGL_NO_SURFACE);
		frameStart(); uploadInstance(itemPos);
		glUseProgram(inst); glBindVertexArray(ivao);
		GlState b5 = Capture();
		bool h5b = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		printf("[5] item instanciado: primer frame %s (esperado no), segundo frame %s\n", h5a ? "SI" : "no", h5b ? "si" : "NO");
		if (h5a || !h5b) fails++;
		fails += Compare(b5, Capture(), "[5] despues del item instanciado");
		uiDraw();
		ShadersOnSwap(d, EGL_NO_SURFACE);

		// 6: el rival (sesion del mundo), despues tu brazo junto a la camara y la UI
		frameStart();
		glUseProgram(actor); glBindVertexArray(vao);
		glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(model));
		bool h6a = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		glm::mat4 arm = glm::translate(glm::mat4(1.0f), glm::vec3(0.15f, -0.12f, -0.08f));
		glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(arm));
		glm::mat4 armScale = glm::scale(glm::mat4(1.0f), glm::vec3(0.3f, 0.2f, 0.3f));
		glUniformMatrix4fv(glGetUniformLocation(actor, "Bones"), 1, GL_FALSE, glm::value_ptr(armScale));
		GlState b6 = Capture();
		bool h6b = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
		int trigHand = g_shLastTrigger.load();
		bool handSession = g_shSess.active && g_shSess.kind == 1;
		fails += Compare(b6, Capture(), "[6] despues del brazo");
		glUniformMatrix4fv(glGetUniformLocation(actor, "Bones"), 1, GL_FALSE, glm::value_ptr(bones[0]));
		bool h6c = uiDraw();
		printf("[6] rival %s, brazo %s (disparo %d = 2 mano, sesion de mano %d), UI compone la mano: disparo %d sesion %d\n",
			h6a ? "si" : "NO", h6b ? "si" : "NO", trigHand, handSession, g_shLastTrigger.load(), g_shSess.active);
		if (!h6a || !h6b || trigHand != SH_TRIG_HAND || !handSession || h6c || g_shLastTrigger.load() != SH_TRIG_UI || g_shSess.active) fails++;

		// 7a: brazo con el FOV de la mano (50 en vez de 70) a 2 bloques: vista de la mano
		{
			glm::mat4 handProj = glm::perspective(glm::radians(50.0f), (float)W / H, 0.05f, 300.0f);
			frameStart();
			glUseProgram(actor); glBindVertexArray(vao);
			glm::mat4 farArm = glm::translate(glm::mat4(1.0f), glm::vec3(0.6f, -0.8f, -1.7f));
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(farArm));
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_proj"), 1, GL_FALSE, glm::value_ptr(handProj));
			int handBefore = g_shAccHand;
			bool h7a = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
			bool hand7a = g_shSess.active && g_shSess.kind == 1 && g_shAccHand == handBefore + 1;
			uiDraw();
			glUseProgram(actor);
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
			printf("[7a] brazo con el FOV de la mano a 2 bloques: %s, capa de mano %d\n", h7a ? "si" : "NO", hand7a);
			if (!h7a || !hand7a) fails++;
			ShadersOnSwap(d, EGL_NO_SURFACE);
		}
		// 7d: un programa "de mundo" (sin a_indices ni uniforms de item) con el FOV de la mano: mano
		{
			static const char* kHeldVS = "#version 300 es\nuniform mat4 u_model[4]; uniform mat4 u_proj; uniform mat4 u_view; in vec3 a_position;\n"
				"void main(){ gl_Position = u_proj * (u_view * (u_model[0] * vec4(a_position,1.0))); }";
			static const char* kHeldFS = "#version 300 es\nprecision highp float; out vec4 o; void main(){ o=vec4(0.6,0.6,0.6,1.0); }";
			GLuint held = mklink(kHeldVS, kHeldFS);
			glm::mat4 handProj = glm::perspective(glm::radians(50.0f), (float)W / H, 0.05f, 300.0f);
			glm::mat4 heldModel(1.0f);
			GLint hp = glGetAttribLocation(held, "a_position");
			GLuint hvao; glGenVertexArrays(1, &hvao); glBindVertexArray(hvao);
			glBindBuffer(GL_ARRAY_BUFFER, cvbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cebo);
			glEnableVertexAttribArray(hp); glVertexAttribPointer(hp, 3, GL_FLOAT, 0, 12, 0);
			auto drawHeld = [&](const glm::mat4& pr) {
				glUseProgram(held); glBindVertexArray(hvao);
				glUniformMatrix4fv(glGetUniformLocation(held, "u_model"), 1, GL_FALSE, glm::value_ptr(heldModel));
				glUniformMatrix4fv(glGetUniformLocation(held, "u_proj"), 1, GL_FALSE, glm::value_ptr(pr));
				glUniformMatrix4fv(glGetUniformLocation(held, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
				bool h = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
				if (!h) glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
				return h;
			};
			// el item en tu mano: mismo FOV que el mundo, a 1.07 bloques (lo medido en el juego)
			heldModel = glm::translate(glm::mat4(1.0f), glm::vec3(-0.54f, -0.76f, 0.52f));
			frameStart();
			glEnable(GL_BLEND);
			bool blended = drawHeld(proj);   // transparente: no (nubes, selecciones, brillos)
			glDisable(GL_BLEND);
			bool own = drawHeld(proj);
			bool layer = g_shSess.active && g_shSess.kind == 1;
			uiDraw();
			ShadersOnSwap(d, EGL_NO_SURFACE);
			// el mismo programa lejos de todo: no; en la mano del rival: con su modelo
			frameStart();
			heldModel = glm::translate(glm::mat4(1.0f), glm::vec3(6.0f, -1.0f, -9.0f));
			bool far = drawHeld(proj);
			heldModel = glm::translate(glm::mat4(1.0f), rivalFeet - cam + glm::vec3(0.6f, 1.1f, 0.2f));
			bool rivalItem = drawHeld(proj);
			bool worldLayer = g_shSess.active && g_shSess.kind == 0;
			uiDraw();
			bool otherFov = false;
			{
				frameStart();
				heldModel = glm::translate(glm::mat4(1.0f), glm::vec3(0.5f, -0.4f, -1.9f));
				otherFov = drawHeld(handProj);  // FOV propio de la mano a 2 bloques
				uiDraw();
			}
			printf("[7d] item en tu mano %s (capa de mano %d), transparente %s (esperado no), lejos %s (esperado no), en la mano del rival %s (capa del mundo %d), con FOV de mano %s\n",
				own ? "si" : "NO", layer, blended ? "SI" : "no", far ? "SI" : "no", rivalItem ? "si" : "NO", worldLayer, otherFov ? "si" : "NO");
			if (!own || !layer || blended || far || !rivalItem || !worldLayer || !otherFov) fails++;
			ShadersOnSwap(d, EGL_NO_SURFACE);
		}
		// 7b: interfaz ortografica (programa de item con HudOpacity/CurrentColor y T en 0)
		{
			glm::mat4 ortho = glm::ortho(0.0f, (float)W, 0.0f, (float)H, -100.0f, 100.0f);
			glm::mat4 icon = glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(60.0f, 60.0f, 0.0f)), glm::vec3(160.0f));
			auto prepIcon = [&]() {
				glUseProgram(mesh); glBindVertexArray(cvao);
				glUniformMatrix4fv(glGetUniformLocation(mesh, "u_model"), 1, GL_FALSE, glm::value_ptr(icon));
				glUniformMatrix4fv(glGetUniformLocation(mesh, "u_proj"), 1, GL_FALSE, glm::value_ptr(ortho));
				glUniformMatrix4fv(glGetUniformLocation(mesh, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
			};
			auto drawIcon = [&]() { prepIcon(); return ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1); };
			shdUi = false;
			frameStart();
			bool off = drawIcon();
			if (!off) glDrawElementsInstanced(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
			uiDraw();
			ShadersOnSwap(d, EGL_NO_SURFACE);
			shdUi = true;
			frameStart();
			int uiBefore = g_shAccUi;
			prepIcon();
			GlState b7 = Capture();
			bool on = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
			bool uiLayer = g_shSess.active && g_shSess.kind == 1 && g_shAccUi == uiBefore + 1;
			fails += Compare(b7, Capture(), "[7b] despues del icono de la interfaz");
			uiDraw();
			// HUD solo con HudOpacity y u_modelViewProj (sin u_model), como los botones
			static const char* kHudVS = "#version 300 es\nuniform mat4 u_modelViewProj; in vec3 a_position; void main(){ gl_Position = u_modelViewProj*vec4(a_position,1.0); }";
			static const char* kHudFS = "#version 300 es\nprecision highp float; uniform vec4 HudOpacity; out vec4 o; void main(){ o=vec4(0.2,0.2,0.2,HudOpacity.x); }";
			GLuint hud = mklink(kHudVS, kHudFS);
			GLint hp2 = glGetAttribLocation(hud, "a_position");
			GLuint hudVao; glGenVertexArrays(1, &hudVao); glBindVertexArray(hudVao);
			glBindBuffer(GL_ARRAY_BUFFER, cvbo); glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, cebo);
			glEnableVertexAttribArray(hp2); glVertexAttribPointer(hp2, 3, GL_FLOAT, 0, 12, 0);
			glUseProgram(hud);
			glm::mat4 hudMvp = ortho * glm::scale(glm::translate(glm::mat4(1.0f), glm::vec3(400.0f, 60.0f, 0.0f)), glm::vec3(100.0f));
			glUniformMatrix4fv(glGetUniformLocation(hud, "u_modelViewProj"), 1, GL_FALSE, glm::value_ptr(hudMvp));
			glUniform4f(glGetUniformLocation(hud, "HudOpacity"), 1, 1, 1, 1);
			bool hudOn = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
			uiDraw();
			printf("[7b] interfaz: con la opcion apagada %s (esperado no), encendida %s, capa %d, HUD sin u_model %s\n", off ? "SI" : "no", on ? "si" : "NO",
				uiLayer, hudOn ? "si" : "NO");
			if (off || !on || !uiLayer || !hudOn) fails++;
			ShadersOnSwap(d, EGL_NO_SURFACE);
		}
		// 7c: diagnostico de un frame
		{
			ShadersRequestDump();
			ShadersOnSwap(d, EGL_NO_SURFACE);  // queda pedido
			ShadersOnSwap(d, EGL_NO_SURFACE);  // empieza el frame volcado
			frameStart();
			glUseProgram(actor); glBindVertexArray(vao);
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(model));
			ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
			uiDraw();
			ShadersOnSwap(d, EGL_NO_SURFACE);  // termina
			printf("[7c] diagnostico: %d dibujos volcados\n", g_shDumpDoneLines.load());
			if (g_shDumpDoneLines.load() != 2) fails++;
		}
		err = glGetError(); printf("[4-7] glGetError 0x%x\n", err); if (err) fails++;
	}

	// ---- 8: cada relleno y cada contorno, con y sin el mapa de bloques: la
	// imagen tiene que salir igual (el descarte no se come nada visible), sin
	// errores GL y con el estado GL igual
	{
		shdWalls = true; shdUi = true; shdHands = true; shdPulse = false; shdSweep = false;
		static unsigned char a8[W * H * 4], b8[W * H * 4];
		auto frame8 = [&](unsigned char* out, bool tiles, bool& handled) {
			g_shTileFailed = !tiles;
			ShadersOnNormalTick(&me, &level, players);
			ShadersOnTerrainFrame(cam, glm::vec3(0.0f), nullptr);
			g_shCamStamp = GatyoNow();
			glBindFramebuffer(GL_FRAMEBUFFER, sceneFbo);
			glViewport(0, 0, W, H);
			glDisable(GL_SCISSOR_TEST);
			glClearColor(0.3f, 0.45f, 0.7f, 1.0f); glClearDepthf(1.0f); glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
			glEnable(GL_SCISSOR_TEST);
			glUseProgram(actor); glBindVertexArray(vao);
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_model"), 1, GL_FALSE, glm::value_ptr(model));
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_proj"), 1, GL_FALSE, glm::value_ptr(proj));
			glUniformMatrix4fv(glGetUniformLocation(actor, "u_view"), 1, GL_FALSE, glm::value_ptr(view));
			glUniformMatrix4fv(glGetUniformLocation(actor, "Bones"), 2, GL_FALSE, glm::value_ptr(bones[0]));
			handled = ShadersOnDraw(GL_TRIANGLES, 36, GL_UNSIGNED_SHORT, 0, 1);
			glUseProgram(ui);
			GlState s0 = Capture();
			ShadersOnDraw(GL_TRIANGLES, 6, GL_UNSIGNED_SHORT, 0, 1);  // compone
			int diff = Compare(s0, Capture(), "[8] despues de componer") ? 1 : 0;
			ShadersOnSwap(d, EGL_NO_SURFACE);
			glBindFramebuffer(GL_READ_FRAMEBUFFER, sceneFbo);
			glReadPixels(0, 0, W, H, GL_RGBA, GL_UNSIGNED_BYTE, out);
			return diff;
		};
		int bad8 = 0, runs8 = 0;
		auto check8 = [&](const char* what) {
			bool h1 = false, h2 = false;
			int st = frame8(a8, true, h1) + frame8(b8, false, h2);
			int diffPx = 0, painted = 0;
			for (int i = 0; i < W * H; i++) {
				const unsigned char* p = &a8[i * 4];
				const unsigned char* q = &b8[i * 4];
				if (abs(p[0] - q[0]) > 1 || abs(p[1] - q[1]) > 1 || abs(p[2] - q[2]) > 1) diffPx++;
				if (abs(p[0] - 77) > 3 || abs(p[1] - 115) > 3 || abs(p[2] - 179) > 3) painted++;
			}
			GLenum e8 = glGetError();
			runs8++;
			if (diffPx || st || e8 || !h1 || !h2 || painted < 200) {
				bad8++;
				printf("[8] %s: pixeles distintos con/sin bloques %d, pintados %d, estado %d, glGetError 0x%x, manejado %d/%d\n",
					what, diffPx, painted, st, e8, h1, h2);
			}
		};
		char what[96];
		shdEdgeStyle = 0; shdEdgeWidth = 1.5f;
		for (int m = 0; m <= 12; m++) {
			shdMode = m;
			snprintf(what, sizeof what, "relleno %d", m);
			check8(what);
		}
		shdMode = 0;
		for (float w8 : {1.0f, 6.0f})
			for (int e = 0; e <= 8; e++) {
				shdEdgeStyle = e; shdEdgeWidth = w8;
				snprintf(what, sizeof what, "contorno %d grosor %.0f", e, w8);
				check8(what);
			}
		shdEdgeStyle = 3; shdEdgeWidth = 2.0f; shdGlow = true; shdGlowRadius = 16.0f; shdMode = 7;
		check8("galaxia + neon + brillo exterior de 16 px");
		shdPulse = true; shdSweep = true;
		check8("con pulso y barrido");
		shdPulse = false; shdSweep = false; shdGlow = false; shdEdgeStyle = 0; shdMode = 1; shdEdgeWidth = 1.5f;
		g_shTileFailed = false;
		printf("[8] %d combinaciones, %d con problemas\n", runs8, bad8);
		fails += bad8;

		// ---- 9: si el shader con estilos no compila, el de la build 168 compone igual
		const char* saved = kShFragment;
		kShFragment = "#version 300 es\nprecision highp float; void main() { esto no compila }";
		g_shProgram = 0;
		bool ok9 = ShEnsureProgram();
		shdMode = 7; shdEdgeStyle = 5;
		bool h9 = false;
		int st9 = frame8(a8, true, h9);
		GLenum e9 = glGetError();
		int painted9 = 0;
		for (int i = 0; i < W * H; i++) if (a8[i * 4 + 0] > 235 && a8[i * 4 + 1] > 235 && a8[i * 4 + 2] > 235) painted9++;
		printf("[9] respaldo: programa %s, simple %d, manejado %d, estado %d, glGetError 0x%x, contorno blanco %d px\n",
			ok9 ? "listo" : "NO", g_shLegacy.load(), h9, st9, e9, painted9);
		if (!ok9 || !g_shLegacy.load() || !h9 || st9 || e9 || painted9 < 50) fails++;
		kShFragment = saved;
		g_shProgram = 0;
		bool back9 = ShEnsureProgram();
		printf("[9] vuelta al shader con estilos: %s, simple %d\n", back9 ? "si" : "NO", g_shLegacy.load());
		if (!back9 || g_shLegacy.load()) fails++;

		// ---- 10: el origen del modelo como en el telefono (1.41 bloques arriba de
		// los pies, T.y = -0.21 a la altura de la camara): el recorte llega a los
		// pies y el degradado baja parejo por todo el cuerpo, sin un corte
		{
			const float lift = 1.41f;
			float v10[8][8];
			for (int i = 0; i < 8; i++) {
				v10[i][0] = (i & 1) ? 0.3f : -0.3f; v10[i][1] = ((i & 2) ? 1.8f : 0.0f) - lift; v10[i][2] = (i & 4) ? 0.3f : -0.3f;
				v10[i][3] = 0; v10[i][4] = 0.85f; v10[i][5] = 0.6f; v10[i][6] = 0.5f; v10[i][7] = 1;
			}
			GLuint vao10, vbo10;
			glGenVertexArrays(1, &vao10); glBindVertexArray(vao10);
			glGenBuffers(1, &vbo10); glBindBuffer(GL_ARRAY_BUFFER, vbo10); glBufferData(GL_ARRAY_BUFFER, sizeof v10, v10, GL_STATIC_DRAW);
			glBindBuffer(GL_ELEMENT_ARRAY_BUFFER, ebo);
			glEnableVertexAttribArray(ap); glVertexAttribPointer(ap, 3, GL_FLOAT, 0, 32, 0);
			glEnableVertexAttribArray(ai); glVertexAttribPointer(ai, 1, GL_FLOAT, 0, 32, (void*)12);
			glEnableVertexAttribArray(acol); glVertexAttribPointer(acol, 4, GL_FLOAT, 0, 32, (void*)16);
			GLuint savedVao = vao;
			glm::mat4 savedModel = model;
			vao = vao10;
			model = glm::translate(glm::mat4(1.0f), rivalFeet + glm::vec3(0.0f, lift, 0.0f) - cam);
			shdMode = 4; shdEdgeStyle = 0; shdEdgeWidth = 1.5f; shdStyleOpacity = 1.0f;
			bool h10 = false;
			int st10 = frame8(a8, true, h10);
			auto toPx = [&](const glm::vec3& w) {
				glm::vec4 c = proj * view * glm::vec4(w - cam, 1.0f);
				return glm::vec2((c.x / c.w * 0.5f + 0.5f) * W, (c.y / c.w * 0.5f + 0.5f) * H);
			};
			glm::vec2 feetPx = toPx(rivalFeet), headPx = toPx(rivalFeet + glm::vec3(0.0f, 1.8f, 0.0f));
			int x = (int)lroundf(feetPx.x), maxJump = 0, rows = 0;
			for (int y = (int)feetPx.y + 6; y < (int)headPx.y - 6; y++) {
				const unsigned char* p = &a8[(y * W + x) * 4];
				const unsigned char* q = &a8[((y + 1) * W + x) * 4];
				for (int c = 0; c < 3; c++) maxJump = std::max(maxJump, abs(p[c] - q[c]));
				rows++;
			}
			bool rectFeet = g_shSess.rect[1] <= feetPx.y - 2.0f;
			float by0 = g_shSess.nBoxes ? g_shSess.boxes[0][1] * H : -1.0f, by1 = g_shSess.nBoxes ? g_shSess.boxes[0][3] * H : -1.0f;
			printf("[10] origen a la altura de los ojos: manejado %d, estado %d, recorte desde y=%.0f (pies en %.0f) %s, caja %.0f-%.0f (pies %.0f, cabeza %.0f), salto maximo entre filas %d en %d filas\n",
				h10, st10, g_shSess.rect[1], feetPx.y, rectFeet ? "ok" : "CORTA LAS PIERNAS", by0, by1, feetPx.y, headPx.y, maxJump, rows);
			if (!h10 || st10 || !rectFeet || maxJump > 12 || rows < 50 || // la caja cubre de los pies a la cabeza (con el fondo de la caja 3D un poco mas abajo)
				by0 > feetPx.y + 1.0f || by0 < feetPx.y - 25.0f || by1 < headPx.y - 1.0f || by1 > headPx.y + 25.0f) fails++;
			vao = savedVao;
			model = savedModel;
			shdStyleOpacity = 0.8f;
		}
		shdMode = 1; shdEdgeStyle = 0;
	}
	// fin de frame sin sesion
	ShadersOnSwap(d, EGL_NO_SURFACE);
	printf("frame %u\n", g_shFrame.load());
	printf(fails ? "FALLOS: %d\n" : "TODO OK\n", fails);
	return fails ? 1 : 0;
}
