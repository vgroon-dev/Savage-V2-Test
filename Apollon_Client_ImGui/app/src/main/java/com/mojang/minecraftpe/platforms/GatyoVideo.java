package com.mojang.minecraftpe.platforms;

import android.graphics.SurfaceTexture;
import android.media.AudioAttributes;
import android.media.MediaPlayer;
import android.os.Build;
import android.view.Surface;
import java.io.FileInputStream;

// Video de fondo del menu (videobg_gatyo.h). MediaPlayer decodifica a una
// SurfaceTexture hecha sobre una textura OES del contexto GL del overlay
// (Platform2); el hilo GL llama a update() cada frame y copia el ultimo cuadro
// a una textura comun que ImGui dibuja como la imagen de fondo.
//
// open/update/setPaused/setVolume/close corren en el hilo GL. El hilo GL no
// tiene Looper, asi que los avisos del MediaPlayer llegan por el hilo
// principal: todo lo que comparten va bajo el lock de la clase.
public final class GatyoVideo {
    private static SurfaceTexture texture;
    private static Surface surface;
    private static MediaPlayer player;
    private static volatile boolean frameReady;
    private static int width, height;
    private static int state;          // 0 sin video, 1 preparando, 2 listo, -1 error
    private static boolean paused;
    private static float volume;
    // ultima posicion de cada cierre: el video sigue donde iba al volver a
    // abrirse (contexto GL nuevo, menu cerrado mucho rato)
    private static String lastPath;
    private static int lastPosition;

    private GatyoVideo() {
    }

    public static synchronized boolean open(int textureName, String path, float vol, boolean keepPosition, boolean startPaused) {
        close();
        if (!keepPosition || !path.equals(lastPath)) lastPosition = 0;
        lastPath = path;
        paused = startPaused;
        volume = clamp(vol);
        FileInputStream in = null;
        try {
            texture = new SurfaceTexture(textureName);
            texture.setOnFrameAvailableListener(new SurfaceTexture.OnFrameAvailableListener() {
                public void onFrameAvailable(SurfaceTexture st) {
                    frameReady = true;
                }
            });
            surface = new Surface(texture);
            final MediaPlayer mp = new MediaPlayer();
            player = mp;
            state = 1;
            // la app lee su propia carpeta; el proceso del reproductor no
            // siempre puede abrir rutas de /sdcard/Android/data
            in = new FileInputStream(path);
            mp.setDataSource(in.getFD());
            mp.setSurface(surface);
            mp.setLooping(true);
            mp.setVolume(volume, volume);
            if (Build.VERSION.SDK_INT >= 21) {
                mp.setAudioAttributes(new AudioAttributes.Builder()
                    .setUsage(AudioAttributes.USAGE_GAME)
                    .setContentType(AudioAttributes.CONTENT_TYPE_MOVIE)
                    .build());
            }
            mp.setOnPreparedListener(new MediaPlayer.OnPreparedListener() {
                public void onPrepared(MediaPlayer m) {
                    synchronized (GatyoVideo.class) {
                        if (m != player) return;
                        state = 2;
                        width = m.getVideoWidth();
                        height = m.getVideoHeight();
                        try {
                            int duration = m.getDuration();
                            if (lastPosition > 0 && (duration <= 0 || lastPosition < duration)) m.seekTo(lastPosition);
                            if (!paused) m.start();
                        } catch (Throwable t) {
                            state = -1;
                        }
                    }
                }
            });
            mp.setOnVideoSizeChangedListener(new MediaPlayer.OnVideoSizeChangedListener() {
                public void onVideoSizeChanged(MediaPlayer m, int w, int h) {
                    synchronized (GatyoVideo.class) {
                        if (m != player) return;
                        width = w;
                        height = h;
                    }
                }
            });
            mp.setOnErrorListener(new MediaPlayer.OnErrorListener() {
                public boolean onError(MediaPlayer m, int what, int extra) {
                    synchronized (GatyoVideo.class) {
                        if (m == player) state = -1;
                    }
                    return true;
                }
            });
            mp.prepareAsync();
            return true;
        } catch (Throwable t) {
            close();
            state = -1;
            return false;
        } finally {
            try {
                if (in != null) in.close();
            } catch (Throwable ignored) {
            }
        }
    }

    // Toma el cuadro nuevo si hay. Devuelve 1 si la textura OES cambio (y deja
    // su matriz en matrix), 0 si no hay nada nuevo, -1 si el video fallo.
    public static synchronized int update(float[] matrix) {
        if (state < 0) return -1;
        if (texture == null) return 0;
        if (!frameReady) return 0;
        frameReady = false;
        try {
            texture.updateTexImage();
            texture.getTransformMatrix(matrix);
            return 1;
        } catch (Throwable t) {
            state = -1;
            return -1;
        }
    }

    public static synchronized int videoWidth() {
        return width;
    }

    public static synchronized int videoHeight() {
        return height;
    }

    public static synchronized void setPaused(boolean pause) {
        paused = pause;
        if (player == null || state != 2) return;
        try {
            if (pause) {
                if (player.isPlaying()) player.pause();
            } else if (!player.isPlaying()) {
                player.start();
            }
        } catch (Throwable t) {
            state = -1;
        }
    }

    public static synchronized void setVolume(float vol) {
        volume = clamp(vol);
        if (player == null) return;
        try {
            player.setVolume(volume, volume);
        } catch (Throwable ignored) {
        }
    }

    public static synchronized void close() {
        if (player != null) {
            try {
                if (state == 2) lastPosition = player.getCurrentPosition();
            } catch (Throwable ignored) {
            }
            try {
                player.release();
            } catch (Throwable ignored) {
            }
            player = null;
        }
        if (surface != null) {
            try {
                surface.release();
            } catch (Throwable ignored) {
            }
            surface = null;
        }
        if (texture != null) {
            try {
                texture.setOnFrameAvailableListener(null);
                texture.release();
            } catch (Throwable ignored) {
            }
            texture = null;
        }
        frameReady = false;
        width = height = 0;
        state = 0;
    }

    private static float clamp(float v) {
        return v < 0f ? 0f : (v > 1f ? 1f : v);
    }
}
