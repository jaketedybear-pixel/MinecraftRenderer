package com.minecraft.renderer;

import android.view.Surface;

public class RendererThread extends Thread {
    private Surface mSurface;
    private boolean mRunning = false;
    private boolean mPaused = false;
    private int mWidth = 800;
    private int mHeight = 600;

    public RendererThread(Surface surface) {
        mSurface = surface;
    }

    @Override
    public void run() {
        mRunning = true;
        NativeRenderer.initRenderer(mSurface);
        NativeRenderer.onSurfaceChanged(mWidth, mHeight);

        while (mRunning) {
            synchronized (this) {
                while (mPaused) {
                    try {
                        wait();
                    } catch (InterruptedException e) {
                        break;
                    }
                }
            }
            NativeRenderer.drawFrame();
        }
        NativeRenderer.shutdownRenderer();
    }

    public void stopRenderer() {
        mRunning = false;
        synchronized (this) {
            notify();
        }
    }

    public void onSurfaceChanged(int width, int height) {
        mWidth = width;
        mHeight = height;
        NativeRenderer.onSurfaceChanged(width, height);
    }

    public void onResume() {
        synchronized (this) {
            mPaused = false;
            notify();
        }
    }

    public void onPause() {
        synchronized (this) {
            mPaused = true;
        }
    }
}