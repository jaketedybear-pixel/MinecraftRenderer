package com.minecraft.renderer;

import android.app.Activity;
import android.os.Bundle;
import android.view.Window;
import android.view.WindowManager;
import android.widget.FrameLayout;

public class MainActivity extends Activity {
    private RendererSurface mSurface;

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        getWindow().setFlags(WindowManager.LayoutParams.FLAG_FULLSCREEN,
                WindowManager.LayoutParams.FLAG_FULLSCREEN);
        requestWindowFeature(Window.FEATURE_NO_TITLE);

        FrameLayout layout = new FrameLayout(this);
        mSurface = new RendererSurface(this);
        layout.addView(mSurface);
        setContentView(layout);
    }

    @Override
    protected void onResume() {
        super.onResume();
        mSurface.onResume();
    }

    @Override
    protected void onPause() {
        super.onPause();
        mSurface.onPause();
    }
}