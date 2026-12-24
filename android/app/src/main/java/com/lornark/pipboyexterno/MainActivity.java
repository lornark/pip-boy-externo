package com.lornark.pipboyexterno;

import android.app.Activity;
import android.graphics.Color;
import android.os.Bundle;
import android.os.Handler;
import android.os.Looper;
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
import android.net.DhcpInfo;
import android.net.wifi.WifiManager;

import org.json.JSONObject;

import java.net.DatagramPacket;
import java.net.DatagramSocket;
import java.net.InetAddress;
import java.net.SocketTimeoutException;
import java.util.ArrayList;
import java.util.LinkedHashMap;
import java.util.Map;

public class MainActivity extends Activity {
    private static final int BG = Color.rgb(16, 21, 19);
    private static final int PANEL = Color.rgb(25, 34, 29);
    private static final int GREEN = Color.rgb(139, 211, 107);
    private EditText addressInput;
    private Button searchButton;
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
        TextView instructions = label("Inicia start-android.bat en la PC. La tablet y la PC deben estar en la misma Wi-Fi.", 14, Color.LTGRAY);
        LinearLayout.LayoutParams helpParams = new LinearLayout.LayoutParams(-1, -2);
        helpParams.topMargin = dp(10);
        panel.addView(instructions, helpParams);

        searchButton = new Button(this);
        searchButton.setText("Buscar PC en Wi-Fi");
        searchButton.setTextColor(Color.rgb(18, 28, 20));
        searchButton.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GREEN));
        LinearLayout.LayoutParams searchParams = new LinearLayout.LayoutParams(-1, -2);
        searchParams.topMargin = dp(20);
        panel.addView(searchButton, searchParams);

        TextView orAddress = label("O escribe la dirección que muestra la PC:", 12, Color.LTGRAY);
        LinearLayout.LayoutParams orParams = new LinearLayout.LayoutParams(-1, -2);
        orParams.topMargin = dp(14);
        panel.addView(orAddress, orParams);

        addressInput = new EditText(this);
        addressInput.setSingleLine(true);
        addressInput.setTextColor(Color.WHITE);
        addressInput.setHintTextColor(Color.GRAY);
        addressInput.setHint("192.168.1.25:47831");
        addressInput.setText(getPreferences(MODE_PRIVATE).getString("address", ""));
        addressInput.setInputType(android.text.InputType.TYPE_CLASS_TEXT | android.text.InputType.TYPE_TEXT_VARIATION_URI);
        addressInput.setSelectAllOnFocus(true);
        LinearLayout.LayoutParams inputParams = new LinearLayout.LayoutParams(-1, -2);
        inputParams.topMargin = dp(5);
        panel.addView(addressInput, inputParams);

        Button connect = new Button(this);
        connect.setText("Conectar al juego");
        connect.setTextColor(Color.rgb(18, 28, 20));
        connect.setBackgroundTintList(android.content.res.ColorStateList.valueOf(GREEN));
        LinearLayout.LayoutParams buttonParams = new LinearLayout.LayoutParams(-1, -2);
        buttonParams.topMargin = dp(5);
        panel.addView(connect, buttonParams);

        message = label("El panel se conecta directamente al puente local de tu PC.", 12, Color.LTGRAY);
        LinearLayout.LayoutParams messageParams = new LinearLayout.LayoutParams(-1, -2);
        messageParams.topMargin = dp(16);
        panel.addView(message, messageParams);

        connect.setOnClickListener(v -> connect());
        searchButton.setOnClickListener(v -> searchForPcs());
        scroll.addView(panel);
        setContentView(scroll);
        if (addressInput.length() > 0) addressInput.setSelection(addressInput.length());
    }

    private static class FoundServer {
        final String name;
        final String url;
        FoundServer(String name, String url) { this.name = name; this.url = url; }
    }

    private void searchForPcs() {
        searchButton.setEnabled(false);
        searchButton.setText("Buscando en la Wi-Fi...");
        message.setText("Buscando PCs con el puente abierto. Puede tardar unos segundos.");
        new Thread(() -> {
            ArrayList<FoundServer> servers = discoverServers();
            new Handler(Looper.getMainLooper()).post(() -> {
                searchButton.setEnabled(true);
                searchButton.setText("Buscar PC en Wi-Fi");
                if (servers.isEmpty()) {
                    message.setText("No encontré una PC. Revisa que ambos equipos estén en la misma Wi-Fi y que start-android.bat siga abierto.");
                    return;
                }
                String[] names = new String[servers.size()];
                for (int i = 0; i < servers.size(); i++) {
                    FoundServer server = servers.get(i);
                    names[i] = server.name + "  ·  " + server.url.replace("http://", "");
                }
                new android.app.AlertDialog.Builder(MainActivity.this)
                    .setTitle("Elige tu PC")
                    .setItems(names, (dialog, which) -> {
                        FoundServer selected = servers.get(which);
                        addressInput.setText(selected.url.replace("http://", ""));
                        getPreferences(MODE_PRIVATE).edit().putString("address", selected.url.replace("http://", "")).apply();
                        showPanel(selected.url + "/");
                    })
                    .setNegativeButton("Cancelar", null)
                    .show();
            });
        }, "pipboy-wifi-search").start();
    }

    private ArrayList<FoundServer> discoverServers() {
        Map<String, FoundServer> found = new LinkedHashMap<>();
        DatagramSocket socket = null;
        try {
            socket = new DatagramSocket();
            socket.setBroadcast(true);
            socket.setSoTimeout(1800);
            InetAddress broadcast = getWifiBroadcastAddress();
            byte[] request = "F4IC_DISCOVER_V1".getBytes("UTF-8");
            socket.send(new DatagramPacket(request, request.length, broadcast, 47832));
            long end = System.currentTimeMillis() + 2200;
            while (System.currentTimeMillis() < end) {
                byte[] data = new byte[1024];
                DatagramPacket packet = new DatagramPacket(data, data.length);
                try {
                    socket.receive(packet);
                    JSONObject response = new JSONObject(new String(packet.getData(), packet.getOffset(), packet.getLength(), "UTF-8"));
                    String url = response.optString("url", "");
                    if (url.startsWith("http://") && url.contains(":47831")) {
                        String name = response.optString("name", "PC Fallout 4");
                        found.put(url, new FoundServer(name, url));
                    }
                } catch (SocketTimeoutException timeout) {
                    break;
                } catch (Exception ignored) { }
            }
        } catch (Exception ignored) {
        } finally {
            if (socket != null) socket.close();
        }
        return new ArrayList<>(found.values());
    }

    private InetAddress getWifiBroadcastAddress() throws Exception {
        WifiManager wifi = (WifiManager) getApplicationContext().getSystemService(WIFI_SERVICE);
        DhcpInfo dhcp = wifi == null ? null : wifi.getDhcpInfo();
        if (dhcp != null && dhcp.ipAddress != 0 && dhcp.netmask != 0) {
            int address = (dhcp.ipAddress & dhcp.netmask) | ~dhcp.netmask;
            return InetAddress.getByAddress(new byte[] {
                (byte) (address & 0xff), (byte) ((address >> 8) & 0xff),
                (byte) ((address >> 16) & 0xff), (byte) ((address >> 24) & 0xff)
            });
        }
        return InetAddress.getByName("255.255.255.255");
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

