package com.lornark.pipboyexterno;

import android.app.Activity;
import android.content.SharedPreferences;
import android.graphics.Color;
import android.os.Bundle;
import android.view.View;
import android.view.Window;
import android.view.WindowManager;
import android.webkit.WebChromeClient;
import android.webkit.WebResourceError;
import android.webkit.WebResourceRequest;
import android.webkit.WebView;
import android.webkit.WebViewClient;
import android.widget.Button;
import android.widget.EditText;
import android.widget.LinearLayout;
import android.widget.ScrollView;
import android.widget.TextView;
import android.widget.Toast;

public class MainActivity extends Activity {
    private static final String PREFS = "pipboy_connection";
    private static final String DEFAULT_ADDRESS = "192.168.1.2:47831";
    private static final int BG = Color.rgb(16, 21, 19);
    private static final int PANEL = Color.rgb(25, 34, 29);
    private static final int GREEN = Color.rgb(139, 211, 107);
    private EditText addressInput;
    private WebView webView;
    private TextView message;
    private LinearLayout connectionBar;

    @Override
    public void onCreate(Bundle state) {
        super.onCreate(state);
        Window window = getWindow();
        window.setStatusBarColor(BG);
        window.setNavigationBarColor(BG);
        window.addFlags(WindowManager.LayoutParams.FLAG_KEEP_SCREEN_ON);
        showConnectScreen();
    }

    private int dp(float value) {
        return (int) (value * getResources().getDisplayMetrics().density + 0.5f);
    }

    private TextView label(String text, float size, int color) {
        TextView view = new TextView(this);
        view.setText(text);
        view.setTextSize(size);
        view.setTextColor(color);
        return view;
    }

    private LinearLayout column() {
        LinearLayout layout = new LinearLayout(this);
        layout.setOrientation(LinearLayout.VERTICAL);
        layout.setPadding(dp(22), dp(24), dp(22), dp(24));
        layout.setBackgroundColor(BG);
        return layout;
    }

    private void showConnectScreen() {
        ScrollView scroll = new ScrollView(this);
        LinearLayout panel = column();
        panel.setGravity(android.view.Gravity.CENTER_VERTICAL);

        TextView title = label("PIP-BOY EXTERNO", 21, GREEN);
        title.setLetterSpacing(0.08f);
        panel.addView(title);
        TextView intro = label("Conecta la tablet al puente de Fallout 4 en tu PC.", 16, Color.WHITE);
        LinearLayout.LayoutParams introParams = new LinearLayout.LayoutParams(-1, -2);
        introParams.topMargin = dp(18);
        panel.addView(intro, introParams);
        TextView instructions = label("En la PC, ejecuta start-android.bat y escribe aquí la dirección que aparece. Ambos equipos deben usar la misma Wi-Fi.", 14, Color.LTGRAY);
        LinearLayout.LayoutParams helpParams = new LinearLayout.LayoutParams(-1, -2);
        helpParams.topMargin = dp(10);
        panel.addView(instructions, helpParams);

        addressInput = new EditText(this);
        addressInput.setSingleLine(true);
        addressInput.setTextColor(Color.WHITE);
        addressInput.setHintTextColor(Color.GRAY);
        addressInput.setHint("192.168.1.25:47831");
        addressInput.setText(getPreferences(MODE_PRIVATE).getString("address", ""));
        addressInput.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_VARIATION_URI);
        addressInput.setSelectAllOnFocus(true);
        LinearLayout.LayoutParams inputParams = new LinearLayout.LayoutParams(-1, -2);
        inputParams.topMargin = dp(22);
        panel.addView(addressInput, inputParams);

        Button connect = new Button(this);
        connect.setText("Conectar al juego");
        connect.setTextColor(Color.rgb(18, 28, 20));
        connect.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GREEN));
        LinearLayout.LayoutParams buttonParams = new LinearLayout.LayoutParams(-1, -2);
        buttonParams.topMargin = dp(12);
        panel.addView(connect, buttonParams);

        message = label("El panel se conecta directamente al puente local de tu PC.", 12, Color.LTGRAY);
        LinearLayout.LayoutParams messageParams = new LinearLayout.LayoutParams(-1, -2);
        messageParams.topMargin = dp(16);
        panel.addView(message, messageParams);

        connect.setOnClickListener(v -> connect());
        scroll.addView(panel);
        setContentView(scroll);
        if (addressInput.length() > 0) addressInput.setSelection(addressInput.length());
    }

    private String makeUrl(String value) {
        String host = value.trim();
        if (host.startsWith("http://")) host = host.substring(7);
        if (host.endsWith("/")) host = host.substring(0, host.length() - 1);
        if (host.length() == 0) return null;
        if (!host.contains(":")) host += ":47831";
        return "http://" + host + "/";
    }

    private void connect() {
        String url = makeUrl(addressInput.getText().toString());
        if (url == null) {
            Toast.makeText(this, "Escribe la dirección que muestra la PC", Toast.LENGTH_LONG).show();
            return;
        }
        getPreferences(MODE_PRIVATE).edit().putString("address", addressInput.getText().toString().trim()).apply();
        showPanel(url);
    }

    private void showPanel(String url) {
        LinearLayout root = new LinearLayout(this);
        root.setOrientation(LinearLayout.VERTICAL);
        root.setBackgroundColor(BG);
        connectionBar = new LinearLayout(this);
        connectionBar.setGravity(android.view.Gravity.CENTER_VERTICAL);
        connectionBar.setPadding(dp(12), dp(5), dp(12), dp(5));
        connectionBar.setBackgroundColor(PANEL);

        Button change = new Button(this);
        change.setText("Wi-Fi / PC");
        change.setTextSize(12);
        change.setOnClickListener(v -> showConnectScreen());
        connectionBar.addView(change, new LinearLayout.LayoutParams(-2, dp(44)));
        TextView address = label(url, 12, Color.LTGRAY);
        address.setSingleLine(true);
        address.setEllipsize(android.text.TextUtils.TruncateAt.MIDDLE);
        LinearLayout.LayoutParams addressParams = new LinearLayout.LayoutParams(0, -2, 1);
        addressParams.leftMargin = dp(10);
        connectionBar.addView(address, addressParams);
        root.addView(connectionBar);

        webView = new WebView(this);
        webView.setBackgroundColor(BG);
        webView.getSettings().setJavaScriptEnabled(true);
        webView.getSettings().setDomStorageEnabled(true);
        webView.getSettings().setLoadWithOverviewMode(true);
        webView.getSettings().setUseWideViewPort(true);
        webView.getSettings().setMixedContentMode(android.webkit.WebSettings.MIXED_CONTENT_NEVER_ALLOW);
        webView.setWebChromeClient(new WebChromeClient());
        webView.setWebViewClient(new WebViewClient() {
            @Override
            public void onPageFinished(WebView view, String page) {
                Toast.makeText(MainActivity.this, "Panel conectado a la PC", Toast.LENGTH_SHORT).show();
            }

            @Override
            public void onReceivedError(WebView view, WebResourceRequest request, WebResourceError error) {
                if (request.isForMainFrame()) showConnectionError();
            }
        });
        root.addView(webView, new LinearLayout.LayoutParams(-1, 0, 1));
        setContentView(root);
        webView.loadUrl(url);
    }

    private void showConnectionError() {
        new android.app.AlertDialog.Builder(this)
            .setTitle("No se pudo conectar")
            .setMessage("Comprueba que Fallout y start-android.bat sigan abiertos, y que la tablet esté en la misma Wi-Fi. También puedes revisar la dirección con el botón Wi-Fi / PC.")
            .setPositiveButton("Volver", (dialog, which) -> showConnectScreen())
            .setNegativeButton("Reintentar", (dialog, which) -> {
                if (webView != null) webView.reload();
            })
            .show();
    }

    @Override
    public void onBackPressed() {
        if (webView != null && webView.canGoBack()) webView.goBack();
        else showConnectScreen();
    }
}

