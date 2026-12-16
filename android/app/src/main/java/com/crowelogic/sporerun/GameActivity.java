package com.crowelogic.sporerun;

import android.app.Activity;
import android.os.Bundle;
import android.media.AudioManager;
import android.net.Uri;
import android.content.Intent;
import android.view.View;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebSettings;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import androidx.webkit.WebViewAssetLoader;
import java.io.ByteArrayInputStream;

public final class GameActivity extends Activity {
    private static final String HOST = "appassets.androidplatform.net";
    private WebView game;
    private static boolean local(Uri u) {
        return "https".equals(u.getScheme()) && HOST.equals(u.getHost())
            && u.getPath() != null && u.getPath().startsWith("/assets/");
    }
    @Override public void onCreate(Bundle state) {
        super.onCreate(state);
        setVolumeControlStream(AudioManager.STREAM_MUSIC);
        immersive();
        WebViewAssetLoader loader = new WebViewAssetLoader.Builder()
            .addPathHandler("/assets/", new WebViewAssetLoader.AssetsPathHandler(this)).build();
        game = new WebView(this);
        game.setBackgroundColor(0xff082d36);
        WebSettings s = game.getSettings();
        s.setJavaScriptEnabled(true);
        s.setDomStorageEnabled(true);
        s.setMediaPlaybackRequiresUserGesture(false);
        s.setAllowFileAccess(false);
        s.setAllowContentAccess(false);
        s.setMixedContentMode(WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        game.setWebViewClient(new WebViewClient() {
            @Override public WebResourceResponse shouldInterceptRequest(WebView v, WebResourceRequest req) {
                if(local(req.getUrl())) {
                    WebResourceResponse response = loader.shouldInterceptRequest(req.getUrl());
                    if(response != null) return response;
                }
                return new WebResourceResponse("text/plain", "UTF-8", 403, "Blocked", java.util.Collections.emptyMap(), new ByteArrayInputStream(new byte[0]));
            }
            @Override public boolean shouldOverrideUrlLoading(WebView v, WebResourceRequest req) {
                Uri u = req.getUrl();
                if(local(u) && ("/assets/index.html".equals(u.getPath()) || "/assets/privacy.html".equals(u.getPath()))) return false;
                if(req.isForMainFrame() && req.hasGesture() && "mailto".equals(u.getScheme()) && u.getSchemeSpecificPart().startsWith("michael@southwestmushrooms.com")) {
                    try { startActivity(new Intent(Intent.ACTION_SENDTO, u)); } catch(android.content.ActivityNotFoundException ignored) {}
                }
                return true;
            }
        });
        setContentView(game);
        game.loadUrl("https://" + HOST + "/assets/index.html");
    }
    private void immersive() {
        getWindow().getDecorView().setSystemUiVisibility(View.SYSTEM_UI_FLAG_IMMERSIVE_STICKY | View.SYSTEM_UI_FLAG_FULLSCREEN | View.SYSTEM_UI_FLAG_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_FULLSCREEN | View.SYSTEM_UI_FLAG_LAYOUT_HIDE_NAVIGATION | View.SYSTEM_UI_FLAG_LAYOUT_STABLE);
    }
    @Override public void onWindowFocusChanged(boolean hasFocus) { super.onWindowFocusChanged(hasFocus); if(hasFocus) immersive(); }
    @Override protected void onPause() { if(game != null) { game.evaluateJavascript("if(typeof pause==='function')pause()", null); game.onPause(); } super.onPause(); }
    @Override protected void onResume() { super.onResume(); if(game != null) game.onResume(); }
    @Override protected void onDestroy() { if(game != null) { game.destroy(); game=null; } super.onDestroy(); }
    @Override public void onBackPressed() { if(game != null) game.evaluateJavascript("if(typeof pause==='function')pause();", null); }
}
