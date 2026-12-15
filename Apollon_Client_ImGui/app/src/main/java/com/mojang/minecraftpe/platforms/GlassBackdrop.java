package com.mojang.minecraftpe.platforms;

import android.app.Activity;
import android.graphics.Bitmap;
import android.os.Build;
import android.os.Handler;
import android.os.HandlerThread;
import android.os.SystemClock;
import android.view.PixelCopy;
import android.view.SurfaceView;
import android.view.View;
import android.view.ViewGroup;
import java.nio.ByteBuffer;

// Capture only Minecraft's SurfaceView, never the composed window (which
// includes our own menu). PixelCopy also works when the game uses Vulkan.
final class GlassBackdrop {
    private static HandlerThread thread;
    private static Handler handler;
    private static SurfaceView source;
    private static Bitmap bitmap;
    private static ByteBuffer pixels;
    private static volatile boolean inFlight;
    private static long nextCapture;
    private static final int[] location = new int[2];

    private static SurfaceView find(View view) {
        SurfaceView best = null;
        if (view instanceof SurfaceView && !(view instanceof Platform2) && view.isShown())
            best = (SurfaceView) view;
        if (view instanceof ViewGroup) {
            ViewGroup group = (ViewGroup) view;
            for (int i = 0; i < group.getChildCount(); ++i) {
                SurfaceView candidate = find(group.getChildAt(i));
                if (candidate != null && (best == null || (long) candidate.getWidth() * candidate.getHeight()
                        > (long) best.getWidth() * best.getHeight())) best = candidate;
            }
        }
        return best;
    }

    // Called on the UI thread by the existing overlay updater. Only one copy
    // can be pending; bitmap and direct buffer are reused between captures.
    static void poll(Activity activity) {
        if (Build.VERSION.SDK_INT < 24 || inFlight) return;
        if (activity == null || activity.isDestroyed()) {
            release();
            if (thread != null) thread.quitSafely();
            thread = null; handler = null; source = null;
            return;
        }
        final int fps = Platform2.getGlassCaptureRate();
        if (fps <= 0 || !activity.hasWindowFocus()) { release(); return; }
        final long now = SystemClock.uptimeMillis();
        if (now < nextCapture) return;
        nextCapture = now + 1000 / fps;
        try {
            if (source == null || !source.isAttachedToWindow() || !source.isShown())
                source = find(activity.getWindow().getDecorView());
            if (source == null || !source.getHolder().getSurface().isValid()) return;
            final int viewWidth = source.getWidth(), viewHeight = source.getHeight();
            if (viewWidth < 1 || viewHeight < 1) return;
            final int limit = fps >= 30 ? 960 : 640;
            final float scale = Math.min(1f, (float) limit / Math.max(viewWidth, viewHeight));
            final int width = Math.max(1, Math.round(viewWidth * scale));
            final int height = Math.max(1, Math.round(viewHeight * scale));
            if (bitmap == null || bitmap.getWidth() != width || bitmap.getHeight() != height) {
                release();
                bitmap = Bitmap.createBitmap(width, height, Bitmap.Config.ARGB_8888);
                pixels = ByteBuffer.allocateDirect(bitmap.getRowBytes() * height);
            }
            if (thread == null) {
                thread = new HandlerThread("GatyoGlassBackdrop"); thread.start();
                handler = new Handler(thread.getLooper());
            }
            source.getLocationOnScreen(location);
            final int x = location[0], y = location[1];
            final Bitmap target = bitmap;
            final ByteBuffer buffer = pixels;
            inFlight = true;
            PixelCopy.request(source, target, result -> {
                try {
                    if (result == PixelCopy.SUCCESS && Platform2.getGlassCaptureRate() > 0) {
                        buffer.clear(); target.copyPixelsToBuffer(buffer); buffer.rewind();
                        Platform2.submitGlassBackdrop(buffer, width, height, target.getRowBytes(), x, y, viewWidth, viewHeight);
                    }
                } catch (Throwable ignored) {
                    // Protected/unavailable surfaces retain the regular material.
                } finally { inFlight = false; }
            }, handler);
        } catch (Throwable ignored) {
            inFlight = false; nextCapture = now + 1000;
        }
    }

    private static void release() {
        if (bitmap != null) bitmap.recycle();
        bitmap = null; pixels = null;
    }
}
