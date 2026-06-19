package com.minecraft.renderer;

import android.content.Context;
import android.graphics.PixelFormat;
import android.view.SurfaceHolder;
import android.view.SurfaceView;

public class RendererSurface extends SurfaceView implements SurfaceHolder.Callback {
    private RendererThread mRendererThread;
    private String mCacheDir;

    public RendererSurface(Context context) {
        super(context);
        getHolder().addCallback(this);
        setFormat(PixelFormat.RGBA_8888);
        setFocusable(true);
        setFocusableInTouchMode(true);
        mCacheDir = context.getFilesDir().getAbsolutePath() + "/shadercache";
    }

    @Override
    public void surfaceCreated(SurfaceHolder holder) {
        NativeRenderer.setCacheDir(mCacheDir);
        mRendererThread = new RendererThread(holder.getSurface());
        mRendererThread.start();
    }

    @Override
    public void surfaceChanged(SurfaceHolder holder, int format, int width, int height) {
        if (mRendererThread != null) {
            mRendererThread.onSurfaceChanged(width, height);
        }
    }

    @Override
    public void surfaceDestroyed(SurfaceHolder holder) {
        if (mRendererThread != null) {
            mRendererThread.stopRenderer();
            try {
                mRendererThread.join();
            } catch (InterruptedException e) {
                e.printStackTrace();
            }
            mRendererThread = null;
        }
    }

    public void onResume() {
        if (mRendererThread != null) mRendererThread.onResume();
    }

    public void onPause() {
        if (mRendererThread != null) mRendererThread.onPause();
    }
}