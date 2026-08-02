package com.example.telecommande;

import android.content.Context;
import android.hardware.ConsumerIrManager;
import android.util.Log;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothSocket;
import android.os.Handler;
import android.os.Looper;
import android.widget.Toast;

import androidx.annotation.NonNull;
import androidx.annotation.Nullable;
import java.io.IOException;
import java.util.UUID;
import okhttp3.OkHttpClient;
import okhttp3.Request;
import okhttp3.Response;
import okhttp3.WebSocket;
import okhttp3.WebSocketListener;

public class RemoteManager {
    private static final String TAG = "RemoteManager";
    private Context context;
    private ConsumerIrManager irManager;
    private OkHttpClient client;
    private WebSocket webSocket;
    private boolean isWebSocketConnected = false;
    private BluetoothSocket btSocket;
    private static final UUID BT_UUID = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB");

    public RemoteManager(Context context) {
        this.context = context;
        this.irManager = (ConsumerIrManager) context.getSystemService(Context.CONSUMER_IR_SERVICE);
        this.client = new OkHttpClient();
    }

    private void showToast(String message) {
        new Handler(Looper.getMainLooper()).post(() -> 
            Toast.makeText(context, message, Toast.LENGTH_SHORT).show()
        );
    }

    public boolean isWebSocketConnected() {
        return isWebSocketConnected;
    }

    public void sendIR(String protocol, String action, String method, String address) {
        String hexCode = getHexCodeForAction(action);
        String formattedMessage = protocol.toUpperCase() + ":" + hexCode;

        Log.d(TAG, "Envoi: " + formattedMessage + " via " + method);

        if (method.contains("WebSocket")) {
            sendWebSocket(formattedMessage);
        } else if (method.contains("HTTP")) {
            sendHttpRequest("http://" + address + "/ir?code=" + formattedMessage);
        } else if (method.contains("Bluetooth")) {
            sendBluetooth(address, formattedMessage);
        }

        if (irManager != null && irManager.hasIrEmitter()) {
            transmitInternal(protocol, hexCode);
        }
    }

    public String getHexCodeForAction(String action) {
        switch (action) {
            case "btn_power": case "Power": return "FFA25D";
            case "btn_mute": case "Mute": return "FFC23D";
            case "btn_play": return "FF02FD";
            case "btn_pause": return "FF22DD";
            case "btn_back": return "FFC23D";
            case "1": return "FF30CF";
            case "2": return "FF18E7";
            case "3": return "FF7A85";
            case "4": return "FF10EF";
            case "5": return "FF38C7";
            case "6": return "FF5AA5";
            case "7": return "FF42BD";
            case "8": return "FF4AB5";
            case "9": return "FF52AD";
            case "0": return "FF6897";
            case "+": return "FF629D";
            case "-": return "FFA857";
            case "OK": return "FF02FD";
            case "MENU": return "FFE21D";
            case "BACK": return "FF22DD";
            case "EXIT": return "FF52AD";
            case "GUIDE": return "FF4AB5";
            case "PP": return "FF629D";
            default: return "000000";
        }
    }

    private void transmitInternal(String protocol, String hexCode) {
        Log.d(TAG, "IR Interne: " + protocol + " " + hexCode);
    }

    public void sendHttpRequest(String url) {
        new Thread(() -> {
            Request request = new Request.Builder().url(url).build();
            try (Response response = client.newCall(request).execute()) {
                Log.d(TAG, "HTTP Response: " + response.code());
            } catch (Exception e) {
                Log.e(TAG, "HTTP Error", e);
            }
        }).start();
    }

    public void connectWebSocket(String url) {
        if (isWebSocketConnected) return;

        Request request = new Request.Builder().url(url).build();
        webSocket = client.newWebSocket(request, new WebSocketListener() {
            @Override
            public void onOpen(@NonNull WebSocket webSocket, @NonNull Response response) {
                isWebSocketConnected = true;
                Log.d(TAG, "WebSocket: Connecté!");
                showToast("Mifandray amin'ny ESP32!");
            }

            @Override
            public void onFailure(@NonNull WebSocket webSocket, @NonNull Throwable t, @Nullable Response response) {
                isWebSocketConnected = false;
                Log.e(TAG, "WebSocket Error: " + t.getMessage());
                showToast("Tsy tafa ny fifandraisana!");
            }

            @Override
            public void onClosing(@NonNull WebSocket webSocket, int code, @NonNull String reason) {
                isWebSocketConnected = false;
            }

            @Override
            public void onClosed(@NonNull WebSocket webSocket, int code, @NonNull String reason) {
                isWebSocketConnected = false;
            }
        });
    }

    public void sendWebSocket(String message) {
        if (webSocket != null && isWebSocketConnected) {
            webSocket.send(message);
        } else {
            showToast("Tsy mbola mifandray ny WiFi!");
        }
    }

    public void sendBluetooth(String deviceAddress, String data) {
        new Thread(() -> {
            try {
                BluetoothAdapter adapter = BluetoothAdapter.getDefaultAdapter();
                if (adapter == null || !adapter.isEnabled()) return;
                BluetoothDevice device = null;
                for (BluetoothDevice d : adapter.getBondedDevices()) {
                    if (d.getName().equals(deviceAddress) || d.getAddress().equals(deviceAddress)) {
                        device = d;
                        break;
                    }
                }
                if (device != null) {
                    if (btSocket == null || !btSocket.isConnected()) {
                        btSocket = device.createRfcommSocketToServiceRecord(BT_UUID);
                        btSocket.connect();
                    }
                    btSocket.getOutputStream().write((data + "\n").getBytes());
                }
            } catch (IOException e) {
                Log.e(TAG, "Bluetooth Error", e);
                btSocket = null;
            }
        }).start();
    }
}
