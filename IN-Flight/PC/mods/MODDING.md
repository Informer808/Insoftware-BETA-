# IN-Flight Modding

Ein Mod ist ein Ordner in `mods/` mit einer `mod.json`:

```json
{
  "name": "Mein Mod",
  "autor": "Dein Name",
  "version": "1.0",
  "beschreibung": "Was der Mod macht (steht im Launcher unter der Liste)",
  "flugzeug": { "farbe": [1,0,0], "schub_faktor": 1.2 },
  "map": { "tageszeit": "nacht", "wetter": "regen" },
  "grafik": { "neon": true, "sterne": 2.0, "nebel": 0.5 }
}
```

- Im Launcher Mods anklicken = aktiv, mehrere gleichzeitig sind ok.
  Die Auswahl wird pro Instanz in `instanzen/<instanz>/mods.txt`
  gespeichert und beim naechsten Start wieder geladen.
- Mitgelieferte Mods (alle wirken wirklich im Spiel):
  - `beispiel-flugzeug-rot` - rote Akzente + etwas mehr Schub-Look
  - `beispiel-nacht-neon` - Nacht + Neon-Akzente
  - `808-blau` - leuchtend blaue 808-Lackierung
  - `gold-flugzeug` - goldene Akzente
  - `sonnenuntergang` - Start im Abendlicht
  - `turbo-schub` - mehr Schub, hoehere Hoechstgeschwindigkeit
  - `arcade-steuerung` - wendiger, spaeterer Stall, weniger Schaden
  - `regenwetter` - Regenstreifen + dichter Nebel
  - `winterwelt` - Schnee-Landschaft + zugefrorener See
  - `riesen-flugzeug` / `mini-flugzeug` - Flugzeug groesser/kleiner
  - `wolkenmeer` - doppelt so viele Wolken
  - `sternen-nacht` - Nacht mit extra vielen Sternen
- Akzent-Prioritaet bei mehreren Farb-Mods: Gold > 808-Blau > Rot > Neon.
- Eigene Mods: Ordner kopieren, `name`/`beschreibung` in `mod.json`
  aendern - der Launcher zeigt sie sofort an (Button "Neu laden").
  Neue Spieleffekte fuer eigene Ordnernamen brauchen Code in `main.cpp`
  (Funktion `WinMain`, Mod-Liste) - die mitgelieferten Namen sind die,
  die das Spiel schon kennt.
- Grafikpakete liegen in `grafikpakete/<name>/paket.json` und werden
  im Launcher ausgewaehlt (`ultra` = mehr Baeume/Wolken/Terrain-Details).
- Instanzen: `instanzen/<name>/` mit eigener `config.txt`
  (Renderer, Grafikpaket, Aufloesung) und `mods.txt`.
