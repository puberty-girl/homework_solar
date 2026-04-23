# Solar System — návod ke spuštění

Interaktivní 3D model sluneční soustavy v OpenGL.  
Funguje pouze na **macOS**.

---

## Co je potřeba nainstalovat

### 1. Xcode Command Line Tools
```bash
xcode-select --install
```

### 2. Homebrew (pokud není nainstalován)
```bash
/bin/bash -c "$(curl -fsSL https://raw.githubusercontent.com/Homebrew/install/HEAD/install.sh)"
```

### 3. Závislosti
```bash
brew install cmake glfw glm
```

---

## Sestavení a spuštění

```bash
# 1. Přejít do složky projektu
cd cesta/do/složky/mmd

# 2. Vytvořit složku pro sestavení
mkdir -p build && cd build

# 3. Nakonfigurovat
cmake ..

# 4. Sestavit
cmake --build .

# 5. Spustit
./SolarSystem
```

---

## Ovládání

| Gesto / Tlačítko | Akce |
|---|---|
| Dva prsty vlevo/vpravo | Otočení kamery |
| Dva prsty nahoru/dolů | Náklon kamery |
| Ctrl + dva prsty | Zoom |
| LMB + táhnout | Také otočení |
| ESC | Konec |

---

## Struktura projektu

```
mmd/
├── src/
│   ├── main.cpp       — hlavní soubor, shadery, herní smyčka
│   ├── planet.h       — struktura planety a generování sféry
│   ├── camera.h       — orbitální kamera
│   ├── shader.h       — kompilace GLSL shaderů
│   ├── glad.c         — načítač OpenGL (neměnit)
│   └── stb_image.cpp  — načítač textur (neměnit)
├── include/           — hlavičkové soubory GLAD a stb_image
├── textures/          — textury planet (JPG)
├── build/             — složka sestavení (vytváří se ručně)
└── CMakeLists.txt     — konfigurace sestavení
```
