package org.libsdl.app;

import android.Manifest;
import android.app.Activity;
import android.bluetooth.BluetoothAdapter;
import android.bluetooth.BluetoothDevice;
import android.bluetooth.BluetoothSocket;
import android.content.pm.PackageManager;
import android.os.Build;

import java.io.InputStream;
import java.io.OutputStream;
import java.nio.charset.StandardCharsets;
import java.util.Set;
import java.util.UUID;

public class BluetoothBridge {
    private static final UUID SPP_UUID = UUID.fromString("00001101-0000-1000-8000-00805F9B34FB");
    private static BluetoothSocket socket = null;
    private static InputStream inStream = null;
    private static OutputStream outStream = null;

    public static synchronized boolean connect(String target) {
        disconnect();
        try {
            Activity act = (Activity) SDLActivity.getContext();
            if (Build.VERSION.SDK_INT >= 31 && act != null) {
                if (act.checkSelfPermission(Manifest.permission.BLUETOOTH_CONNECT) != PackageManager.PERMISSION_GRANTED) {
                    act.requestPermissions(new String[]{Manifest.permission.BLUETOOTH_CONNECT}, 101);
                    return false;
                }
            }

            BluetoothAdapter adapter = BluetoothAdapter.getDefaultAdapter();
            if (adapter == null || !adapter.isEnabled()) return false;

            Set<BluetoothDevice> bonded = adapter.getBondedDevices();
            if (bonded == null || bonded.isEmpty()) return false;

            String query = (target == null) ? "" : target.trim().toLowerCase();
            BluetoothDevice chosen = null;

            for (BluetoothDevice d : bonded) {
                String name = (d.getName() != null) ? d.getName().toLowerCase() : "";
                String addr = (d.getAddress() != null) ? d.getAddress().toLowerCase() : "";
                if (!query.isEmpty()) {
                    if (addr.equals(query) || name.contains(query)) {
                        chosen = d;
                        break;
                    }
                } else {
                    if (name.contains("obd") || name.contains("elm") || name.contains("v-link") || name.contains("konnwei")) {
                        chosen = d;
                        break;
                    }
                }
            }

            if (chosen == null) return false;
            adapter.cancelDiscovery();

            try {
                socket = chosen.createRfcommSocketToServiceRecord(SPP_UUID);
                socket.connect();
            } catch (Exception e1) {
                try { if (socket != null) socket.close(); } catch (Exception ignored) {}
                // Fallback for Chinese ELM327 clones
                socket = (BluetoothSocket) chosen.getClass()
                        .getMethod("createRfcommSocket", int.class)
                        .invoke(chosen, 1);
                socket.connect();
            }

            inStream = socket.getInputStream();
            outStream = socket.getOutputStream();
            return true;
        } catch (Exception e) {
            disconnect();
            return false;
        }
    }

    public static synchronized void disconnect() {
        try { if (inStream != null) inStream.close(); } catch (Exception ignored) {}
        try { if (outStream != null) outStream.close(); } catch (Exception ignored) {}
        try { if (socket != null) socket.close(); } catch (Exception ignored) {}
        inStream = null;
        outStream = null;
        socket = null;
    }

    public static synchronized boolean writeData(String data) {
        if (outStream == null) return false;
        try {
            outStream.write(data.getBytes(StandardCharsets.US_ASCII));
            outStream.flush();
            return true;
        } catch (Exception e) {
            disconnect();
            return false;
        }
    }

    public static synchronized String readUntilPrompt(int promptChar, int timeoutMs) {
        if (inStream == null) return "";
        StringBuilder sb = new StringBuilder();
        int elapsed = 0;
        final int stepMs = 15;
        try {
            while (elapsed < timeoutMs) {
                if (inStream.available() > 0) {
                    int b = inStream.read();
                    if (b < 0) break;
                    if (b == promptChar) break;
                    sb.append((char) b);
                } else {
                    Thread.sleep(stepMs);
                    elapsed += stepMs;
                }
            }
        } catch (Exception e) {
            disconnect();
        }
        return sb.toString();
    }
}