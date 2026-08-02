package com.example.telecommande;

import android.os.Bundle;
import android.view.View;
import android.view.ViewGroup;
import android.widget.AdapterView;
import android.widget.Button;
import android.widget.EditText;
import android.widget.ImageButton;
import android.widget.Spinner;
import android.widget.Toast;

import androidx.activity.EdgeToEdge;
import androidx.appcompat.app.AppCompatActivity;
import androidx.core.graphics.Insets;
import androidx.core.view.ViewCompat;
import androidx.core.view.WindowInsetsCompat;

public class MainActivity extends AppCompatActivity {

    private RemoteManager remoteManager;
    private EditText editAddress;
    private Spinner spinnerConnection;
    private Spinner spinnerProtocol;

    private static final String DEFAULT_WIFI_IP = "192.168.4.1";
    private static final String DEFAULT_BT_NAME = "ESP32_Remote";

    @Override
    protected void onCreate(Bundle savedInstanceState) {
        super.onCreate(savedInstanceState);
        EdgeToEdge.enable(this);
        setContentView(R.layout.activity_main);
        
        remoteManager = new RemoteManager(this);
        editAddress = findViewById(R.id.edit_address);
        spinnerConnection = findViewById(R.id.spinner_connection);
        spinnerProtocol = findViewById(R.id.spinner_protocol);

        // Pre-fill default address
        editAddress.setText(DEFAULT_WIFI_IP);

        // Change default address based on selected method
        spinnerConnection.setOnItemSelectedListener(new AdapterView.OnItemSelectedListener() {
            @Override
            public void onItemSelected(AdapterView<?> parent, View view, int position, long id) {
                String method = parent.getItemAtPosition(position).toString();
                if (method.contains("Wi-Fi")) {
                    editAddress.setText(DEFAULT_WIFI_IP);
                } else if (method.contains("Bluetooth")) {
                    editAddress.setText(DEFAULT_BT_NAME);
                }
            }
            @Override
            public void onNothingSelected(AdapterView<?> parent) {}
        });

        View mainView = findViewById(R.id.main);
        ViewCompat.setOnApplyWindowInsetsListener(mainView, (v, insets) -> {
            Insets systemBars = insets.getInsets(WindowInsetsCompat.Type.systemBars());
            v.setPadding(systemBars.left, systemBars.top, systemBars.right, systemBars.bottom);
            return insets;
        });

        setupClickListeners((ViewGroup) mainView);

        findViewById(R.id.btn_connect).setOnClickListener(v -> {
            String address = editAddress.getText().toString();
            String method = spinnerConnection.getSelectedItem().toString();
            
            if (address.isEmpty()) {
                Toast.makeText(this, "Veuillez entrer une adresse", Toast.LENGTH_SHORT).show();
                return;
            }

            if (method.contains("WebSocket")) {
                remoteManager.connectWebSocket("ws://" + address + ":81");
                Toast.makeText(this, "Connexion WebSocket vers " + address, Toast.LENGTH_SHORT).show();
            } else if (method.contains("Bluetooth")) {
                Toast.makeText(this, "Bluetooth sélectionné pour : " + address, Toast.LENGTH_SHORT).show();
            } else {
                Toast.makeText(this, "Mode HTTP sélectionné pour : " + address, Toast.LENGTH_SHORT).show();
            }
        });
    }

    private void setupClickListeners(ViewGroup viewGroup) {
        for (int i = 0; i < viewGroup.getChildCount(); i++) {
            View child = viewGroup.getChildAt(i);
            if (child.getId() == R.id.bottom_settings) continue;

            if (child instanceof ViewGroup) {
                setupClickListeners((ViewGroup) child);
            } else if (child instanceof Button || child instanceof ImageButton) {
                child.setOnClickListener(v -> {
                    String actionName = "";
                    if (v instanceof Button) {
                        actionName = ((Button) v).getText().toString();
                    } else if (v.getContentDescription() != null) {
                        actionName = v.getContentDescription().toString();
                    } else {
                        try {
                            actionName = v.getResources().getResourceEntryName(v.getId());
                        } catch (Exception e) {
                            actionName = "Action_" + v.getId();
                        }
                    }

                    handleAction(actionName);
                });
            }
        }
    }

    private void handleAction(String action) {
        String method = spinnerConnection.getSelectedItem().toString();
        String protocol = spinnerProtocol.getSelectedItem().toString();
        String address = editAddress.getText().toString().trim();

        // Raha tsy nisy nampidirina dia ampiasao ny default
        if (address.isEmpty()) {
            if (method.contains("Wi-Fi")) {
                address = DEFAULT_WIFI_IP;
            } else if (method.contains("Bluetooth")) {
                address = DEFAULT_BT_NAME;
            }
        }

        Toast.makeText(this, "Envoi (" + method + ") : " + action, Toast.LENGTH_SHORT).show();
        
        // Fandefasana ny baiko
        remoteManager.sendIR(protocol, action, method, address);
    }
}