Generating placeholder champion icons

If you don't have the champion PNGs in `assets/`, there's a small script that will generate simple placeholder icons (no copyrighted artwork).

1. Install Python 3.8+ if you don't have it: https://www.python.org/downloads/
2. Install Pillow:

```powershell
python -m pip install --user pillow
```

3. Run the generator from the project root (PowerShell):

```powershell
py -3 .\tools\generate_icons.py
# or
python .\tools\generate_icons.py
```

This will create 20 PNG files under `assets/` named after each champion (e.g. `Ashe.png`).
