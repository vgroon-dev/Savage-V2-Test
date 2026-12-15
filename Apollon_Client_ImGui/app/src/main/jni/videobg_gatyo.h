#pragma once
// ---------------------------------------------------------------------------
// Video de fondo del menu. GatyoVideo.java reproduce el archivo con
// MediaPlayer sobre una SurfaceTexture atada a una textura OES de este
// contexto; cada cuadro nuevo se copia (shader samplerExternalOES) a una
// textura 2D comun, que el menu dibuja igual que la imagen de fondo y que el
// cristal liquido puede capturar como fuente.
//
// Todo corre en el hilo GL del overlay (Platform2.step). El video se abre
// recien cuando el fondo se dibuja, se pausa cuando el menu deja de verse y se
// cierra del todo si sigue oculto un rato (el ultimo cuadro queda en la
// textura, asi al volver no hay un hueco mientras se prepara de nuevo).
// ---------------------------------------------------------------------------
#include <jni.h>
#include <EGL/egl.h>
#include <GLES3/gl3.h>
#include <string>
#include <unistd.h>

#ifndef GL_TEXTURE_EXTERNAL_OES
#define GL_TEXTURE_EXTERNAL_OES 0x8D65
#endif
#ifndef GL_TEXTURE_BINDING_EXTERNAL_OES
#define GL_TEXTURE_BINDING_EXTERNAL_OES 0x8D67
#endif

std::string BackgroundVideoPath();  // gatyo_ui.h

namespace GatyoVideoBg {
enum Status { ST_OFF, ST_LOADING, ST_PLAYING, ST_MISSING, ST_ERROR };

constexpr int kPauseAfterFrames = 12;     // frames sin dibujar el fondo antes de pausar
constexpr int kCloseAfterFrames = 60 * 30; // ~30 s oculto: se suelta el decodificador
constexpr int kMaxSide = 1280;            // lado mayor de la textura de destino

static EGLContext ctx = EGL_NO_CONTEXT;
static GLuint oes = 0, color = 0, fbo = 0, program = 0, vao = 0, vbo = 0;
static GLint locMatrix = -1, locVideo = -1;
static int texW = 0, texH = 0;      // textura de destino
static int videoW = 0, videoH = 0;  // tamaño real (para el recorte "cover")
static bool opened = false, paused = false, hasFrame = false;
static bool failed = false, missing = false, glBroken = false;
static bool reopen = false, keepPosition = true;
static bool notifyError = false;    // gatyo_ui avisa una vez por intento
static float lastVolume = -1.0f;
static int lastDrawnFrame = -100000;

static jclass cls = nullptr;
static jmethodID mOpen = nullptr, mUpdate = nullptr, mPause = nullptr, mVolume = nullptr, mClose = nullptr;
static jmethodID mWidth = nullptr, mHeight = nullptr;
static jfloatArray matrixArray = nullptr;
static bool javaTried = false;

static bool ClearException(JNIEnv* env) {
	if (!env->ExceptionCheck()) return false;
	env->ExceptionClear();
	return true;
}

static bool EnsureJava(JNIEnv* env) {
	if (cls) return true;
	if (javaTried) return false;
	javaTried = true;
	// llamado desde Platform2.step: FindClass usa el class loader del juego
	jclass local = env->FindClass("com/mojang/minecraftpe/platforms/GatyoVideo");
	if (ClearException(env) || !local) return false;
	cls = (jclass)env->NewGlobalRef(local);
	env->DeleteLocalRef(local);
	// con una excepcion pendiente no se puede seguir llamando a JNI
	bool missingMethod = false;
	auto method = [&](const char* name, const char* sig) -> jmethodID {
		if (missingMethod) return nullptr;
		jmethodID id = env->GetStaticMethodID(cls, name, sig);
		if (ClearException(env) || !id) missingMethod = true;
		return missingMethod ? nullptr : id;
	};
	mOpen = method("open", "(ILjava/lang/String;FZZ)Z");
	mUpdate = method("update", "([F)I");
	mPause = method("setPaused", "(Z)V");
	mVolume = method("setVolume", "(F)V");
	mClose = method("close", "()V");
	mWidth = method("videoWidth", "()I");
	mHeight = method("videoHeight", "()I");
	jfloatArray arr = missingMethod ? nullptr : env->NewFloatArray(16);
	if (ClearException(env) || missingMethod || !arr) {
		env->DeleteGlobalRef(cls);
		cls = nullptr;
		return false;
	}
	matrixArray = (jfloatArray)env->NewGlobalRef(arr);
	env->DeleteLocalRef(arr);
	return true;
}

static GLuint CompileShader(GLenum type, const char* src) {
	GLuint s = glCreateShader(type);
	glShaderSource(s, 1, &src, nullptr);
	glCompileShader(s);
	GLint ok = 0;
	glGetShaderiv(s, GL_COMPILE_STATUS, &ok);
	if (!ok) {
		glDeleteShader(s);
		return 0;
	}
	return s;
}

// Las coordenadas de la SurfaceTexture tienen t=0 abajo; la fila 0 del FBO
// queda arriba en ImGui (como las imagenes cargadas), por eso se invierte t.
static const char* kVertex =
	"attribute vec2 aPos;\n"
	"uniform mat4 uTex;\n"
	"varying vec2 vUv;\n"
	"void main() {\n"
	"  vec2 st = vec2(aPos.x * 0.5 + 0.5, 0.5 - aPos.y * 0.5);\n"
	"  vUv = (uTex * vec4(st, 0.0, 1.0)).xy;\n"
	"  gl_Position = vec4(aPos, 0.0, 1.0);\n"
	"}\n";
static const char* kFragment =
	"#extension GL_OES_EGL_image_external : require\n"
	"precision mediump float;\n"
	"uniform samplerExternalOES uVideo;\n"
	"varying vec2 vUv;\n"
	"void main() {\n"
	"  gl_FragColor = vec4(texture2D(uVideo, vUv).rgb, 1.0);\n"
	"}\n";

static bool EnsureGl() {
	if (glBroken) return false;
	if (!program) {
		GLuint vs = CompileShader(GL_VERTEX_SHADER, kVertex);
		GLuint fs = CompileShader(GL_FRAGMENT_SHADER, kFragment);
		if (!vs || !fs) {
			if (vs) glDeleteShader(vs);
			if (fs) glDeleteShader(fs);
			glBroken = true;
			return false;
		}
		GLuint p = glCreateProgram();
		glAttachShader(p, vs);
		glAttachShader(p, fs);
		glBindAttribLocation(p, 0, "aPos");
		glLinkProgram(p);
		glDeleteShader(vs);
		glDeleteShader(fs);
		GLint ok = 0;
		glGetProgramiv(p, GL_LINK_STATUS, &ok);
		if (!ok) {
			glDeleteProgram(p);
			glBroken = true;
			return false;
		}
		program = p;
		locMatrix = glGetUniformLocation(p, "uTex");
		locVideo = glGetUniformLocation(p, "uVideo");
	}
	if (!vao) {
		static const float quad[8] = {-1, -1, 1, -1, -1, 1, 1, 1};
		GLint prevVao = 0, prevBuffer = 0;
		glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
		glGetIntegerv(GL_ARRAY_BUFFER_BINDING, &prevBuffer);
		glGenVertexArrays(1, &vao);
		glGenBuffers(1, &vbo);
		glBindVertexArray(vao);
		glBindBuffer(GL_ARRAY_BUFFER, vbo);
		glBufferData(GL_ARRAY_BUFFER, sizeof(quad), quad, GL_STATIC_DRAW);
		glEnableVertexAttribArray(0);
		glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 0, nullptr);
		glBindVertexArray(prevVao);
		glBindBuffer(GL_ARRAY_BUFFER, prevBuffer);
	}
	if (!oes) {
		// errores viejos de otro codigo no deben contar como falta de OES
		for (int i = 0; i < 16 && glGetError() != GL_NO_ERROR; ++i) {}
		GLint prev = 0;
		glGetIntegerv(GL_TEXTURE_BINDING_EXTERNAL_OES, &prev);
		glGenTextures(1, &oes);
		glBindTexture(GL_TEXTURE_EXTERNAL_OES, oes);
		glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
		glTexParameteri(GL_TEXTURE_EXTERNAL_OES, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
		glBindTexture(GL_TEXTURE_EXTERNAL_OES, prev);
		// sin la extension OES el driver deja un error y la textura no sirve
		if (glGetError() != GL_NO_ERROR) {
			glDeleteTextures(1, &oes);
			oes = 0;
			glBroken = true;
			return false;
		}
	}
	return true;
}

// La textura de destino guarda el ultimo cuadro aunque el video se cierre.
static void DeleteTarget() {
	if (fbo) glDeleteFramebuffers(1, &fbo);
	if (color) glDeleteTextures(1, &color);
	fbo = color = 0;
	texW = texH = 0;
	hasFrame = false;
}

static bool EnsureTarget(int w, int h) {
	if (color && fbo && w == texW && h == texH) return true;
	GLint prevTex = 0, prevFbo = 0;
	glGetIntegerv(GL_TEXTURE_BINDING_2D, &prevTex);
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
	if (!color) glGenTextures(1, &color);
	glBindTexture(GL_TEXTURE_2D, color);
	glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, w, h, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
	glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
	if (!fbo) glGenFramebuffers(1, &fbo);
	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, color, 0);
	bool ok = glCheckFramebufferStatus(GL_FRAMEBUFFER) == GL_FRAMEBUFFER_COMPLETE;
	glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
	glBindTexture(GL_TEXTURE_2D, prevTex);
	if (!ok) {
		DeleteTarget();
		return false;
	}
	texW = w;
	texH = h;
	hasFrame = false;
	return true;
}

static void Blit(const float* matrix) {
	int w = videoW > 0 ? videoW : 640, h = videoH > 0 ? videoH : 360;
	float scale = ImMin(1.0f, (float)kMaxSide / (float)ImMax(w, h));
	w = ImMax(1, (int)(w * scale + 0.5f));
	h = ImMax(1, (int)(h * scale + 0.5f));
	if (!EnsureTarget(w, h)) return;

	GLint prevFbo = 0, prevProgram = 0, prevVao = 0, prevActive = 0, prevOes = 0, viewport[4];
	glGetIntegerv(GL_FRAMEBUFFER_BINDING, &prevFbo);
	glGetIntegerv(GL_CURRENT_PROGRAM, &prevProgram);
	glGetIntegerv(GL_VERTEX_ARRAY_BINDING, &prevVao);
	glGetIntegerv(GL_ACTIVE_TEXTURE, &prevActive);
	glGetIntegerv(GL_VIEWPORT, viewport);
	GLboolean blend = glIsEnabled(GL_BLEND), scissor = glIsEnabled(GL_SCISSOR_TEST);
	GLboolean depth = glIsEnabled(GL_DEPTH_TEST), cull = glIsEnabled(GL_CULL_FACE), stencil = glIsEnabled(GL_STENCIL_TEST);
	glActiveTexture(GL_TEXTURE0);
	glGetIntegerv(GL_TEXTURE_BINDING_EXTERNAL_OES, &prevOes);

	glBindFramebuffer(GL_FRAMEBUFFER, fbo);
	glViewport(0, 0, w, h);
	glDisable(GL_BLEND);
	glDisable(GL_SCISSOR_TEST);
	glDisable(GL_DEPTH_TEST);
	glDisable(GL_CULL_FACE);
	glDisable(GL_STENCIL_TEST);
	glUseProgram(program);
	glUniformMatrix4fv(locMatrix, 1, GL_FALSE, matrix);
	glUniform1i(locVideo, 0);
	glBindTexture(GL_TEXTURE_EXTERNAL_OES, oes);
	glBindVertexArray(vao);
	glDrawArrays(GL_TRIANGLE_STRIP, 0, 4);

	glBindVertexArray(prevVao);
	glBindTexture(GL_TEXTURE_EXTERNAL_OES, prevOes);
	glActiveTexture(prevActive);
	glUseProgram(prevProgram);
	glBindFramebuffer(GL_FRAMEBUFFER, prevFbo);
	glViewport(viewport[0], viewport[1], viewport[2], viewport[3]);
	if (blend) glEnable(GL_BLEND);
	if (scissor) glEnable(GL_SCISSOR_TEST);
	if (depth) glEnable(GL_DEPTH_TEST);
	if (cull) glEnable(GL_CULL_FACE);
	if (stencil) glEnable(GL_STENCIL_TEST);
	hasFrame = true;
}

static void CloseVideo(JNIEnv* env) {
	if (opened && cls) {
		env->CallStaticVoidMethod(cls, mClose);
		ClearException(env);
	}
	opened = false;
	paused = false;
}

// Contexto GL nuevo: los nombres viejos ya no existen, no se borran.
static void ForgetGl() {
	oes = color = fbo = program = vao = vbo = 0;
	texW = texH = 0;
	hasFrame = false;
	glBroken = false;
}

// El menu llama a esto cada vez que dibuja el fondo.
static void MarkDrawn() { lastDrawnFrame = ImGui::GetFrameCount(); }

// Archivo nuevo (o "recargar"): se abre desde cero en el proximo frame.
static void Reload(bool fromStart) {
	reopen = true;
	if (fromStart) keepPosition = false;
	failed = missing = false;
}

static bool Ready() {
	return hasFrame && color && texW > 0 && texH > 0 && ctx == eglGetCurrentContext();
}

static Status State() {
	if (!uiBgVideo) return ST_OFF;
	if (missing) return ST_MISSING;
	if (failed || glBroken) return ST_ERROR;
	if (opened && hasFrame) return ST_PLAYING;
	return ST_LOADING;
}

// Una vez por frame en Platform2.step, antes de empezar el frame de ImGui.
static void Tick(JNIEnv* env) {
	EGLContext current = eglGetCurrentContext();
	if (!env || current == EGL_NO_CONTEXT) return;
	if (ctx != current) {
		CloseVideo(env);  // su SurfaceTexture apunta a una textura del contexto viejo
		ForgetGl();
		ctx = current;
	}
	if (!uiBgVideo) {
		CloseVideo(env);
		if (color || fbo || oes) {
			DeleteTarget();
			if (oes) glDeleteTextures(1, &oes);
			oes = 0;
		}
		return;
	}
	if (reopen) {
		CloseVideo(env);
		DeleteTarget();
		reopen = false;
	}
	const int hidden = ImGui::GetFrameCount() - lastDrawnFrame;
	if (hidden > kCloseAfterFrames) {
		CloseVideo(env);  // sigue mostrando el ultimo cuadro al volver
		return;
	}
	const float volume = ImClamp(uiBgVideoVolume, 0.0f, 1.0f);
	if (!opened) {
		if (failed || missing || hidden > kPauseAfterFrames) return;
		if (!EnsureJava(env) || !EnsureGl()) {
			failed = true;
			notifyError = true;
			return;
		}
		std::string path = BackgroundVideoPath();
		if (access(path.c_str(), R_OK) != 0) {
			missing = true;
			return;
		}
		jstring jpath = env->NewStringUTF(path.c_str());
		jboolean ok = env->CallStaticBooleanMethod(cls, mOpen, (jint)oes, jpath, volume, (jboolean)keepPosition, (jboolean)false);
		env->DeleteLocalRef(jpath);
		if (ClearException(env) || !ok) {
			failed = true;
			notifyError = true;
			return;
		}
		opened = true;
		paused = false;
		keepPosition = true;
		lastVolume = volume;
	}
	const bool hide = hidden > kPauseAfterFrames;
	if (hide != paused) {
		env->CallStaticVoidMethod(cls, mPause, (jboolean)hide);
		ClearException(env);
		paused = hide;
	}
	if (volume != lastVolume) {
		env->CallStaticVoidMethod(cls, mVolume, volume);
		ClearException(env);
		lastVolume = volume;
	}
	jint result = env->CallStaticIntMethod(cls, mUpdate, matrixArray);
	if (ClearException(env)) result = -1;
	if (result < 0) {
		CloseVideo(env);
		failed = true;
		notifyError = true;
		return;
	}
	if (result == 1) {
		videoW = env->CallStaticIntMethod(cls, mWidth);
		if (ClearException(env)) videoW = 0;
		videoH = env->CallStaticIntMethod(cls, mHeight);
		if (ClearException(env)) videoH = 0;
		float matrix[16];
		env->GetFloatArrayRegion(matrixArray, 0, 16, matrix);
		if (!ClearException(env)) Blit(matrix);
	}
}
}  // namespace GatyoVideoBg
