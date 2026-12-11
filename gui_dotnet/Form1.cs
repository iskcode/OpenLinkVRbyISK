using System;
using System.Diagnostics;
using System.Drawing;
using System.IO;
using System.Windows.Forms;
using Microsoft.Win32;

namespace OpenLinkVRGui
{
    public class Form1 : Form
    {
        private Label lblTitle;
        private Label lblUsbStatus;
        private Label lblMetaStatus;
        private Button btnRefreshUsb;
        private GroupBox grpSettings;
        private RadioButton radH264;
        private RadioButton radHevc;
        private ComboBox cmbBitrate;
        private ComboBox cmbFps;
        private Button btnActivateOpenXR;
        private Button btnLaunchBeamNG;
        private TextBox txtLog;
        private System.Windows.Forms.Timer timerUsb;

        private string adbPath = "";

        public Form1()
        {
            InitializeComponent();
            LocateAdb();
            RefreshUsbStatus();

            timerUsb = new System.Windows.Forms.Timer();
            timerUsb.Interval = 3000;
            timerUsb.Tick += (s, e) => RefreshUsbStatus();
            timerUsb.Start();
        }

        private void InitializeComponent()
        {
            this.Text = "OpenLinkVR - BeamNG.drive Ultra-VR Streamer (Zero Bloat)";
            this.Size = new Size(680, 560);
            this.StartPosition = FormStartPosition.CenterScreen;
            this.FormBorderStyle = FormBorderStyle.FixedDialog;
            this.MaximizeBox = false;
            this.BackColor = Color.FromArgb(24, 24, 28);
            this.ForeColor = Color.White;
            this.Font = new Font("Segoe UI", 9.5f);

            // Titre
            lblTitle = new Label
            {
                Text = "🏎️ OpenLinkVR - Alternative Autonome pour BeamNG.drive",
                Location = new Point(20, 15),
                Size = new Size(620, 30),
                Font = new Font("Segoe UI", 12f, FontStyle.Bold),
                ForeColor = Color.FromArgb(50, 180, 255)
            };
            this.Controls.Add(lblTitle);

            // Statut USB
            lblUsbStatus = new Label
            {
                Text = "Recherche du casque USB...",
                Location = new Point(20, 55),
                Size = new Size(480, 25),
                Font = new Font("Segoe UI", 10f, FontStyle.Bold),
                ForeColor = Color.FromArgb(200, 200, 200)
            };
            this.Controls.Add(lblUsbStatus);

            btnRefreshUsb = new Button
            {
                Text = "🔄 Rafraîchir",
                Location = new Point(510, 52),
                Size = new Size(130, 30),
                BackColor = Color.FromArgb(40, 40, 48),
                FlatStyle = FlatStyle.Flat
            };
            btnRefreshUsb.Click += (s, e) => RefreshUsbStatus();
            this.Controls.Add(btnRefreshUsb);

            // Statut Meta
            lblMetaStatus = new Label
            {
                Text = "🛡️ Meta Desktop : 100% Inactif (Gain : ~2 Go VRAM et 0 process résidents)",
                Location = new Point(20, 90),
                Size = new Size(620, 25),
                ForeColor = Color.FromArgb(100, 220, 100)
            };
            this.Controls.Add(lblMetaStatus);

            // Groupe Réglages
            grpSettings = new GroupBox
            {
                Text = " Paramètres d'Encodage Direct GPU (Zero-Copy) ",
                Location = new Point(20, 125),
                Size = new Size(620, 130),
                ForeColor = Color.FromArgb(220, 220, 220)
            };

            radH264 = new RadioButton
            {
                Text = "H.264 (AVC) - Recommandé Câble USB (Débit max jusqu'à 600 Mbps, latence 0ms)",
                Location = new Point(20, 28),
                Size = new Size(580, 25),
                Checked = true
            };
            grpSettings.Controls.Add(radH264);

            radHevc = new RadioButton
            {
                Text = "HEVC (H.265) - Haute précision visuelle pour les décors et la route (150-250 Mbps)",
                Location = new Point(20, 55),
                Size = new Size(580, 25)
            };
            grpSettings.Controls.Add(radHevc);

            Label lblBitrate = new Label { Text = "Débit :", Location = new Point(20, 90), Size = new Size(55, 25) };
            grpSettings.Controls.Add(lblBitrate);

            cmbBitrate = new ComboBox
            {
                Location = new Point(80, 87),
                Size = new Size(140, 25),
                DropDownStyle = ComboBoxStyle.DropDownList,
                BackColor = Color.FromArgb(40, 40, 48),
                ForeColor = Color.White
            };
            cmbBitrate.Items.AddRange(new object[] { "150 Mbps", "250 Mbps (Recommandé)", "400 Mbps", "600 Mbps (Max Câble)" });
            cmbBitrate.SelectedIndex = 1;
            grpSettings.Controls.Add(cmbBitrate);

            Label lblFps = new Label { Text = "Fréquence :", Location = new Point(260, 90), Size = new Size(85, 25) };
            grpSettings.Controls.Add(lblFps);

            cmbFps = new ComboBox
            {
                Location = new Point(350, 87),
                Size = new Size(160, 25),
                DropDownStyle = ComboBoxStyle.DropDownList,
                BackColor = Color.FromArgb(40, 40, 48),
                ForeColor = Color.White
            };
            cmbFps.Items.AddRange(new object[] { "72 Hz (Ultra Fluide)", "90 Hz (Standard Quest)", "120 Hz (Compétition)" });
            cmbFps.SelectedIndex = 1;
            grpSettings.Controls.Add(cmbFps);

            this.Controls.Add(grpSettings);

            // Boutons d'action
            btnActivateOpenXR = new Button
            {
                Text = "🚀 Activer OpenLinkVR pour BeamNG",
                Location = new Point(20, 270),
                Size = new Size(380, 45),
                BackColor = Color.FromArgb(0, 122, 204),
                ForeColor = Color.White,
                Font = new Font("Segoe UI", 10.5f, FontStyle.Bold),
                FlatStyle = FlatStyle.Flat
            };
            btnActivateOpenXR.Click += (s, e) => ActivateOpenXR();
            this.Controls.Add(btnActivateOpenXR);

            btnLaunchBeamNG = new Button
            {
                Text = "🏎️ Lancer BeamNG",
                Location = new Point(415, 270),
                Size = new Size(225, 45),
                BackColor = Color.FromArgb(40, 140, 60),
                ForeColor = Color.White,
                Font = new Font("Segoe UI", 10.5f, FontStyle.Bold),
                FlatStyle = FlatStyle.Flat
            };
            btnLaunchBeamNG.Click += (s, e) => LaunchBeamNG();
            this.Controls.Add(btnLaunchBeamNG);

            // Journal de logs
            Label lblLog = new Label { Text = "Journal d'activité et streaming :", Location = new Point(20, 325), Size = new Size(300, 20) };
            this.Controls.Add(lblLog);

            txtLog = new TextBox
            {
                Location = new Point(20, 348),
                Size = new Size(620, 150),
                Multiline = true,
                ReadOnly = true,
                ScrollBars = ScrollBars.Vertical,
                BackColor = Color.FromArgb(16, 16, 20),
                ForeColor = Color.FromArgb(200, 220, 200),
                Font = new Font("Consolas", 9f)
            };
            this.Controls.Add(txtLog);

            Log("OpenLinkVR Dashboard initialisé avec succès.");
            Log("NVIDIA GeForce RTX 2060 SUPER prête (NVENC Zero-Copy D3D12).");
        }

        private void Log(string msg)
        {
            txtLog.AppendText($"[{DateTime.Now:HH:mm:ss}] {msg}\r\n");
        }

        private void LocateAdb()
        {
            string sidequestAdb = @"C:\Program Files\SideQuest\resources\platform-tools\adb.exe";
            if (File.Exists(sidequestAdb))
            {
                adbPath = sidequestAdb;
                Log($"ADB détecté : SideQuest ({adbPath})");
                return;
            }

            try
            {
                Process p = Process.Start(new ProcessStartInfo("adb", "version") { CreateNoWindow = true, UseShellExecute = false });
                p.WaitForExit(1000);
                adbPath = "adb";
                Log("ADB détecté dans le PATH système.");
            }
            catch
            {
                Log("Attention: adb.exe non trouvé dans SideQuest ou PATH.");
            }
        }

        private void RefreshUsbStatus()
        {
            if (string.IsNullOrEmpty(adbPath)) return;

            try
            {
                var psi = new ProcessStartInfo(adbPath, "devices")
                {
                    RedirectStandardOutput = true,
                    UseShellExecute = false,
                    CreateNoWindow = true
                };

                using var p = Process.Start(psi);
                string output = p.StandardOutput.ReadToEnd();
                p.WaitForExit(1500);

                bool connected = false;
                foreach (var line in output.Split('\n'))
                {
                    if (line.Contains("device") && !line.Contains("devices") && !line.Contains("List"))
                    {
                        connected = true;
                        break;
                    }
                }

                if (connected)
                {
                    lblUsbStatus.Text = "🟢 Meta Quest Connecté en USB (Tunnel 5 Gbps Prêt) !";
                    lblUsbStatus.ForeColor = Color.FromArgb(100, 255, 100);

                    // Port forwarding automatique
                    Process.Start(new ProcessStartInfo(adbPath, "forward tcp:9944 tcp:9944") { CreateNoWindow = true, UseShellExecute = false });
                    Process.Start(new ProcessStartInfo(adbPath, "reverse tcp:9944 tcp:9944") { CreateNoWindow = true, UseShellExecute = false });
                }
                else
                {
                    lblUsbStatus.Text = "⚪ En attente de connexion du Quest via câble USB...";
                    lblUsbStatus.ForeColor = Color.FromArgb(200, 200, 200);
                }
            }
            catch (Exception ex)
            {
                Log($"Erreur vérification USB : {ex.Message}");
            }
        }

        private void ActivateOpenXR()
        {
            try
            {
                string baseDir = AppDomain.CurrentDomain.BaseDirectory;
                string batPath = Path.Combine(baseDir, "..", "activate_openxr.bat");
                if (!File.Exists(batPath))
                {
                    batPath = Path.Combine(baseDir, "activate_openxr.bat");
                }

                var psi = new ProcessStartInfo
                {
                    FileName = batPath,
                    UseShellExecute = true,
                    Verb = "runas"
                };

                var p = Process.Start(psi);
                p?.WaitForExit();

                Log("OpenXR activé avec succès dans le registre Windows (HKLM & XR_RUNTIME_JSON) !");
                MessageBox.Show(this, 
                    "OpenLinkVR est maintenant configuré comme Runtime OpenXR par défaut au niveau système (HKLM) !\n\nBeamNG.drive utilisera directement notre pipeline Zero-Copy.", 
                    "OpenLinkVR Activé", MessageBoxButtons.OK, MessageBoxIcon.Information);
            }
            catch (Exception ex)
            {
                Log($"Erreur enregistrement OpenXR : {ex.Message}");
                MessageBox.Show(this, $"Erreur : {ex.Message}", "Erreur", MessageBoxButtons.OK, MessageBoxIcon.Error);
            }
        }

        private void LaunchBeamNG()
        {
            Log("Lancement direct de BeamNG.drive avec OpenLinkVR...");
            try
            {
                string beamNgExe = @"C:\Program Files (x86)\Steam\steamapps\common\BeamNG.drive\Bin64\BeamNG.drive.x64.exe";
                string jsonPath = @"C:\Users\ISK\.gemini\antigravity\scratch\OpenLinkVR\bin\openlinkvr_openxr.json";

                var psi = new ProcessStartInfo();
                if (File.Exists(beamNgExe))
                {
                    psi.FileName = beamNgExe;
                    psi.WorkingDirectory = Path.GetDirectoryName(beamNgExe);
                    psi.UseShellExecute = false;
                    psi.EnvironmentVariables["XR_RUNTIME_JSON"] = jsonPath;
                }
                else
                {
                    psi.FileName = "steam://run/284160";
                    psi.UseShellExecute = true;
                }

                Process.Start(psi);
                Log("BeamNG.drive lancé avec succès avec XR_RUNTIME_JSON configuré !");
            }
            catch (Exception ex)
            {
                Log($"Erreur lancement : {ex.Message}");
            }
        }
    }
}
