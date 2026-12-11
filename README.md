# 🏎️ OpenLinkVR

**Alternative Open Source & Ultra-Légère à Meta Quest Desktop pour BeamNG.drive (DirectX 12)**

---

## 🚀 Pourquoi OpenLinkVR ?

1. **Zéro Bloatware Meta** : Aucun processus en arrière-plan (`OVRServer_x64`, `OculusDash`), aucun store, aucune télémétrie.
2. **Gain Immédiat de Performances** :
   - **~2 Go de VRAM libérés** pour les textures et la géométrie de BeamNG.
   - **Charge CPU réduite** : la simulation physique de BeamNG ne subit plus de concurrence avec les threads Meta.
3. **Pipeline 100% DirectX 12 Natif (Zero-Copy)** :
   - Élimination complète de la couche de traduction **D3D11On12** de Meta découverte lors de l'analyse Ghidra.
   - Encodage direct de la swapchain D3D12 sur le GPU via **NVIDIA NVENC** (RTX 2060 SUPER).
4. **Transport USB Insensible aux Déconnexions** :
   - Tunnel socket direct via ADB USB (5 Gbps).
   - Plus de timeouts agressifs lors des violents crashs de véhicules.

---

## 🛠️ Utilisation en 1 Clic

1. **Brancher le câble USB** entre le PC et le Meta Quest.
2. Lancer **`OpenLinkVRGui.exe`** situé dans le dossier `bin\`.
3. Le tableau de bord affiche automatiquement :
   - `🟢 Meta Quest Connecté en USB (Tunnel 5 Gbps Prêt) !`
4. Cliquer sur **« 🚀 Activer OpenLinkVR pour BeamNG »** (une seule fois).
5. Dans le casque, ouvrir le client **ALVR** (dans la section *Sources inconnues*).
6. Cliquer sur **« 🏎️ Lancer BeamNG »** et activer la VR dans les options (`Options > Affichage > VR`).
7. Profitez d'une fluidité maximale à 90 / 120 FPS constants !
