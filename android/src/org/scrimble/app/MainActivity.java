package org.scrimble.app;

import android.app.Activity;
import android.content.ActivityNotFoundException;
import android.content.Intent;
import android.graphics.Color;
import android.graphics.Insets;
import android.net.Uri;
import android.os.Build;
import android.os.Bundle;
import android.print.PrintAttributes;
import android.print.PrintManager;
import android.view.ViewGroup;
import android.view.WindowInsets;
import android.webkit.JavascriptInterface;
import android.webkit.ValueCallback;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceRequest;
import android.webkit.WebResourceResponse;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.FrameLayout;
import android.widget.Toast;

import java.io.IOException;
import java.util.Collections;
import java.util.Map;

public final class MainActivity extends Activity {
    private static final String HOST = "scrimble.local";
    private static final int PICK_IMAGE = 1;
    private WebView editor;
    private ValueCallback<Uri[]> pendingImage;

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        int background = Color.rgb(20, 20, 20);

        FrameLayout viewport = new FrameLayout(this);
        viewport.setBackgroundColor(background);
        if (Build.VERSION.SDK_INT >= Build.VERSION_CODES.VANILLA_ICE_CREAM) {
            getWindow().setDecorFitsSystemWindows(false);
            viewport.setOnApplyWindowInsetsListener((view, insets) -> {
                Insets safeArea = insets.getInsets(
                    WindowInsets.Type.systemBars() | WindowInsets.Type.displayCutout() | WindowInsets.Type.ime());
                // Resize and position the WebView itself so its CSS viewport starts inside the system bars.
                view.setPadding(safeArea.left, safeArea.top, safeArea.right, safeArea.bottom);
                return WindowInsets.CONSUMED;
            });
        } else {
            getWindow().setStatusBarColor(background);
            getWindow().setNavigationBarColor(background);
        }

        editor = new WebView(this);
        editor.setBackgroundColor(background);
        editor.getSettings().setJavaScriptEnabled(true);
        editor.getSettings().setDomStorageEnabled(true);
        editor.getSettings().setAllowFileAccess(false);
        editor.getSettings().setAllowContentAccess(true);
        editor.addJavascriptInterface(new PrintBridge(), "ScrimbleAndroid");
        editor.setWebViewClient(new AssetClient());
        editor.setWebChromeClient(new WebChromeClient() {
            @Override
            public boolean onShowFileChooser(WebView webView, ValueCallback<Uri[]> callback, FileChooserParams params) {
                if (pendingImage != null) pendingImage.onReceiveValue(null);
                pendingImage = callback;
                Intent intent = new Intent(Intent.ACTION_OPEN_DOCUMENT);
                intent.addCategory(Intent.CATEGORY_OPENABLE);
                intent.setType("image/*");
                try {
                    startActivityForResult(intent, PICK_IMAGE);
                } catch (ActivityNotFoundException e) {
                    pendingImage = null;
                    callback.onReceiveValue(null);
                    Toast.makeText(MainActivity.this, "No image picker is available.", Toast.LENGTH_SHORT).show();
                }
                return true;
            }
        });
        viewport.addView(editor, new FrameLayout.LayoutParams(
            ViewGroup.LayoutParams.MATCH_PARENT, ViewGroup.LayoutParams.MATCH_PARENT));
        setContentView(viewport);
        viewport.requestApplyInsets();
        editor.loadUrl("https://" + HOST + "/index.html");
    }

    @Override
    protected void onActivityResult(int request, int result, Intent data) {
        super.onActivityResult(request, result, data);
        if (request == PICK_IMAGE && pendingImage != null) {
            ValueCallback<Uri[]> callback = pendingImage;
            pendingImage = null;
            callback.onReceiveValue(WebChromeClient.FileChooserParams.parseResult(result, data));
        }
    }

    @Override
    protected void onDestroy() {
        if (pendingImage != null) pendingImage.onReceiveValue(null);
        editor.removeJavascriptInterface("ScrimbleAndroid");
        ViewGroup parent = (ViewGroup) editor.getParent();
        if (parent != null) parent.removeView(editor);
        editor.destroy();
        super.onDestroy();
    }

    private final class PrintBridge {
        @JavascriptInterface
        public void printDocument(String title) {
            runOnUiThread(() -> {
                if (isFinishing() || isDestroyed()) return;
                PrintManager printing = getSystemService(PrintManager.class);
                if (printing == null) return;
                PrintAttributes attributes = new PrintAttributes.Builder()
                    .setMediaSize(PrintAttributes.MediaSize.NA_LETTER)
                    .setMinMargins(PrintAttributes.Margins.NO_MARGINS)
                    .setColorMode(PrintAttributes.COLOR_MODE_COLOR)
                    .build();
                printing.print(title, editor.createPrintDocumentAdapter(title), attributes);
            });
        }
    }

    private final class AssetClient extends WebViewClient {
        @Override
        public boolean shouldOverrideUrlLoading(WebView view, WebResourceRequest request) {
            return true;
        }

        @Override
        public WebResourceResponse shouldInterceptRequest(WebView view, WebResourceRequest request) {
            Uri uri = request.getUrl();
            if (!"https".equals(uri.getScheme()) || !HOST.equals(uri.getHost())) return unavailable();
            String path = uri.getPath();
            if (path == null) return unavailable();
            String type;
            switch (path) {
                case "/index.html": type = "text/html"; break;
                case "/style.css": type = "text/css"; break;
                case "/editor.js": type = "text/javascript"; break;
                case "/assets/alpine.jpg": type = "image/jpeg"; break;
                case "/assets/scrimble.svg": type = "image/svg+xml"; break;
                default: return unavailable();
            }
            try {
                Map<String, String> headers = Collections.singletonMap("Content-Security-Policy",
                    "default-src 'none'; script-src 'self'; style-src 'self' 'unsafe-inline'; img-src 'self' data:; base-uri 'none'; form-action 'none'");
                return new WebResourceResponse(type, type.startsWith("text/") ? "UTF-8" : null,
                    200, "OK", headers, getAssets().open(path.substring(1)));
            } catch (IOException e) {
                return unavailable();
            }
        }

        private WebResourceResponse unavailable() {
            return new WebResourceResponse("text/plain", "UTF-8", 404, "Not Found", null, null);
        }
    }
}
