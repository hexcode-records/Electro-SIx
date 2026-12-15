# ELECTRO SIX 0.16.0 – Factory-Patterns

Zwölf eigenständige Electro-Grooves. Keine Transkription eines bestehenden Tracks.
V1 Bassdrum / V2 Rim-Percussion / V3 Snare / V4 Tom / V5 kurze leise Hihat / V6 Laser-FX.
Alle Patterns nutzen alle sechs Spuren. Akzente und Ghost-Notes sind als individuelle Velocities gespeichert.

| # | Name | Steps | Swing (0–127) | Charakter |
|---|---|---|---|---|
| 1 | Wireframe Funk | 32 | 0 | Straffer synkopierter Electro mit trockenem Backbeat; rhythmische Laser-Antworten |
| 2 | Autobahn Relay | 32 | 0 | Motorischer Maschinenbeat, Offbeat-Hats und kurze Tom-Antwort; rhythmische Laser-Antworten |
| 3 | Packet Ghosts | 64 | 7 | Luftiger futuristischer Electro mit Half-Time und kleinen Datenstoerungen; rhythmische Laser-Antworten |
| 4 | Planet Circuit | 32 | 12 | Oldschool-Breakdance mit versetzter Kick und perkussivem Gegenrhythmus; rhythmische Laser-Antworten |
| 5 | Simmons Chase | 64 | 0 | Vorwaerts laufender Electro mit gestaffelten Hexagon-Tom-Fills; rhythmische Laser-Antworten |
| 6 | Substation Swing | 32 | 16 | Gebrochener Bass-Puls mit leichtem Swing und leisen Hat-Ghosts; rhythmische Laser-Antworten |
| 7 | Vacuum Metro | 32 | 0 | Reduzierter Electro mit Platz zwischen Bassdrum, Snare und Laser; rhythmische Laser-Antworten |
| 8 | Laser Assembly | 64 | 4 | Robot-Funk mit acht versetzten Laser-Antworten und Backbeat-Ghosts |
| 9 | Transit 82 | 64 | 0 | Tiefer synkopierter Puls, weite Tom-Antworten und Laser-Telemetrie |
| 10 | Ion Grid | 32 | 5 | Kantiger Maschinenfunk mit kurzen metallischen Gegenakzenten |
| 11 | Orbital Break | 64 | 9 | Gebrochener Electro mit trockenen Ghost-Notes und rollendem Tom-Finale |
| 12 | Neon Dispatch | 32 | 0 | Geradliniger futuristischer Antrieb mit Laser-Call-and-Response |

Die Vorschau spielt je 8 Sekunden pro Pattern bei 120 BPM (insgesamt 96 Sekunden). Sound-Kits: 1, 2, 9, 18, 13, 6, 12, 20, 4, 11, 16, 19.

Beim Start werden diese zwölf Patterns geladen; bis zu 32 Patterns pro User-Kit bleiben möglich. Factory-Sound-Kits wechseln weiterhin nur den Klang. User-Kits laden ihre gespeicherten Patterns.

## Velocity-Gitter

Ein Punkt bedeutet Pause; Zahlen sind Anschlagstärken. Jede Zeile enthält 16 Steps.

### Wireframe Funk

```text
Bar 1
V1 118   .   .   .   .   . 118   .   .   . 118   .   .   .   .   .
V2   .   .   .  76   .   .   .   .   .   .   .  76   .   .   .   .
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .  70
V5  72   .  52   .  72   .  52   .  72   .  52   .  72   .  52   .
V6   .   .   .   .   .  84   .   .   .   .   .   .   .  68   .   .
Bar 2
V1 118   .   .   .   .   . 118   .   .   . 118   .   .  92   .   .
V2   .   .   .  76   .   .   .   .   .   .   .  76   .   .   .   .
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .  88
V5  72   .  52   .  72   .  52   .  72   .  52   .  72   .  52   .
V6   .   .   .   .   .  92   .   .   .   .   .   .   .  76   .   .
```

### Autobahn Relay

```text
Bar 1
V1 112   .   .   . 112   .   .   . 112   .   .   . 112   .   .   .
V2   .   .   .   .   .   .   .  70   .   .   .   .   .   .   .  70
V3   .   .   .   . 112   .   .   .   .   .   .   . 112   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .
V5   .   .  70   .   .   .  70   .   .   .  70   .   .   .  70   .
V6   .   .   .   .   .   .   .  76   .   .   .   .   .   .   .  94
Bar 2
V1 112   .   .   . 112   .   .   . 112   .   .   . 112   .   .   .
V2   .   .   .   .   .   .   .  70   .   .   .   .   .  70   .   .
V3   .   .   .   . 112   .   .   .   .   .   .   . 112   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  70  94
V5   .   .  70   .   .   .  70   .   .   .  70   .   .   .  70  32
V6   .   .   .   .   .   .   .  72   .   .   .   .   .   .   .  88
```

### Packet Ghosts

```text
Bar 1
V1 116   .   .   .   .   .   .   .   .   .   . 116   .   .   .   .
V2   .   .   .   .   .  72   .   .   .   .   .   .   .   .  72   .
V3   .   .   .   .   .   .   .   . 118   .   .   .   .   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .
V5  67   .   .   .  67   .   .   .  67   .   .   .  67  35   .   .
V6   .   .   .   .   .   .  67   .   .   .   .   .   .   .   .  82
Bar 2
V1   .   . 116   .   .   .   .   .   .   . 116   .   .   .   .   .
V2   .   .   .   .   .  72   .   .   .   .   .   .   .   .   .   .
V3   .   .   .  36   .   .   .   . 118   .   .   .   .   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  68  83
V5  67   .   .   .  67   .   .   .  67   .   .   .  67  39   .   .
V6   .   .   .   .   .   .  88   .   .   .   .   .   .   .   .  70
Bar 3
V1 116   .   .   .   .   .   . 116   .   .   .   .   . 116   .   .
V2   .   .   .   .   .  72   .   .   .   .   .   .   .   .  72   .
V3   .   .   .   .   .   .   .   . 118   .   .   .   .   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .
V5  67   .   .   .  67   .   .   .  67   .   .   .  67  36   .   .
V6   .   .   .   .   .   .  78   .   .   .   .   .   .   .   .  91
Bar 4
V1   .   .   .   .   .   .   .   .   .   . 116   .   .   .   .   .
V2   .   .   .   .   .  72   .   .   .   .   .   .   .   .   .   .
V3   .   .   .  40   .   .   .   . 118   .   .   .   .   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  88   .
V5  67   .   .   .  67   .   .   .  67   .   .   .  67  43   .   .
V6   .   .   .   .   .   .  64   .   .   .   .   .   .  84   .   .
```

### Planet Circuit

```text
Bar 1
V1 116   .   . 116   .   . 116   .   .   . 116   .   .   .   .   .
V2   .   .  75   .   .   .   .   .   .  75   .   .   .   .   .  75
V3   .   .   .   . 118   .   .   .   .   .   .  34 118   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  76   .
V5  72   .  54   .  72   .  54  31  72   .  54   .  72   .  54   .
V6   .   .   .   .   .   .   .  88   .   .   .  68   .   .   .   .
Bar 2
V1 116   . 116   .   .   .   . 116   .   . 116   .   .   .   .   .
V2   .   .  75   .   .   .   .   .   .  75   .   .   .   .   .  75
V3   .   .   .   . 118   .   .   .   .   .   .   . 118   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .  88   .   .
V5  72   .  54   .  72   .  54  34  72   .  54   .  72   .  54   .
V6   .   .   .   .   .   .   .  92   .   .   .  80   .   .   .   .
```

### Simmons Chase

```text
Bar 1
V1 116   .   .   .   .   . 116   . 116   .   .   .   .   .   .   .
V2   .   .   .   .   .   .   .   .   .   .   .  72   .   .   .   .
V3   .   .   .   . 114   .   .   .   .   .   .   . 114   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .  62  78  98
V5  73   .  52   .  73   .  52   .  73   .  52   .  73   .  52   .
V6   .   .   .   .   .  70   .   .   .   .   .   .   .   .   .   .
Bar 2
V1 116   .   .   .   .   . 116   .   .   .   .   .   .   .   .   .
V2   .   .   .  72   .   .   .   .   .   .   .   .   .   .   .   .
V3   .   .   .   . 114   .   .   .   .   .   .  33 114   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .  70   .  91
V5  73   .  52   .  73   .  52   .  73   .  52   .  73   .  52   .
V6   .   .   .  92   .   .   .   .   .   .   .  66   .   .   .   .
Bar 3
V1 116   .   .   .   .   . 116   .   .   . 116   .   .   .   .   .
V2   .   .   .   .   .   .   .   .   .   .   .  72   .   .   .   .
V3   .   .   .   . 114   .   .   .   .   .   .   . 114   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .  64  82 100
V5  73   .  52   .  73   .  52   .  73   .  52   .  73   .  52   .
V6   .   .   .   .   .  86   .   .   .   .   .   .   .   .   .   .
Bar 4
V1 116   .   .   .   .   . 116   .   .   . 116   .   .   .   .   .
V2   .   .   .  72   .   .   .   .   .   .   .   .   .   .   .   .
V3   .   .   .   . 114   .   .   .   .   .   .   . 114   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .  68  85 104
V5  73   .  52   .  73   .  52   .  73   .  52   .  73   .  52   .
V6   .   .   .  78   .   .   .   .   .   .   .  96   .   .   .   .
```

### Substation Swing

```text
Bar 1
V1 118   .   .   .   .   .   . 118   .   . 118   .   .   .   .   .
V2   .   .   .  75   .   .   .   .   .  75   .   .   .   .   .  75
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  72   .
V5  70   .  52   .  70  31  52   .  70   .  52   .  70  34  52   .
V6   .   .   .   .   .   .  83   .   .   .   .   .   .   .  72   .
Bar 2
V1 118   .   .   .   .   .   . 118   .   . 118   .   .  91   .   .
V2   .   .   .  75   .   .   .   .   .  75   .   .   .   .   .  75
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  87   .
V5  70   .  52   .  70  32  52   .  70   .  52   .  70  36  52   .
V6   .   .   .   .   .   .  90   .   .   .   .   .   .   .  82   .
```

### Vacuum Metro

```text
Bar 1
V1 120   .   .   .   .   .   .   .   .   . 120   .   .   .   .   .
V2   .   .   .   .   .   .   .  69   .   .   .   .   .   .   .   .
V3   .   .   .   . 114   .   .   .   .   .   .   . 114   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .  75
V5  66   .   .   .  66   .  48   .  66   .   .   .  66   .  48   .
V6   .   .   .  68   .   .   .   .   .   .   .  94   .   .   .   .
Bar 2
V1 120   .   .   .   .   .   .   .   . 120   .   .   .   .   .   .
V2   .   .   .   .   .   .   .  69   .   .   .   .   .   .   .   .
V3   .   .   .   . 114   .   .   .   .   .   .   . 114   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .   .  92
V5  66   .   .   .  66   .  48   .  66   .   .   .  66   .  48   .
V6   .   .   .  72   .   .   .   .   .   .   .  88   .   .   .   .
```

### Laser Assembly

```text
Bar 1
V1 116   .   .   .   .   . 116   .   .   .   . 116   .   .   .   .
V2   .   .  74   .   .   .   .   .   .  74   .   .   .   .   .   .
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  69  88
V5  72   .  51   .  72   .  51   .  72   .  51   .  72   .  51  29
V6   .   .   .  76   .   .   .  98   .   .   .   .   .   .   .   .
Bar 2
V1 116   .   .   .   .   . 116   .   .   .   . 116   .   .   .   .
V2   .   .  74   .   .   .   .   .   .  74   .   .   .   .   .   .
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  82   .
V5  72   .  51   .  72   .  51   .  72   .  51   .  72   .  51  29
V6   .   .   .  82   .   .   .  74   .   .   .   .   .   .   .   .
Bar 3
V1 116   .   . 116   .   .   .   .   .   . 116   .   .   .   .   .
V2   .   .  74   .   .   .   .   .   .  74   .   .   .   .   .   .
V3   .   .   .   . 116   .   .   .   .   .   .  34 116   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  71  92
V5  72   .  51   .  72   .  51   .  72   .  51   .  72   .  51  29
V6   .   .   .  90   .   .   . 100   .   .   .   .   .   .   .   .
Bar 4
V1 116   .   .   .   .   . 116   .   .   .   . 116   .   .   .   .
V2   .   .  74   .   .   .   .   .   .  74   .   .   .   .   .   .
V3   .   .   .   . 116   .   .   .   .   .   .   . 116   .   .  39
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  89   .
V5  72   .  51   .  72   .  51   .  72   .  51   .  72   .  51  29
V6   .   .   .  80   .   .   .  94   .   .   .   .   .   .   .   .
```

### Transit 82

```text
Bar 1
V1 122   .   .   .   .   . 105   .   .   . 115   .   .   .   .   .
V2   .   .   .  74   .   .   .   .   .   .   .   .   .   .  87   .
V3   .   .   .   . 120   .   .   .   .   .   .   . 117   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .  88   .   .   . 104
V5  48   .  62   .  48   .  62   .  48   .  62   .  48   .  62   .
V6   .   .  98   .   .   .   .   .   .   .   .   .   .   .   .   .
Bar 2
V1 120   .   .   .   .   .   . 110   .   . 118   .   .   .   .   .
V2   .   .   .  71   .   .   .   .   .   .   .   .   .   .  84   .
V3   .   .   .   . 122   .   .   .   .   .   .   . 116   .   .  55
V4   .   .   .   .   .   .   .   .   .   .   .  94   .   .   .   .
V5  48   .  62   .  48   .  62   .  48   .  62   .  48   .  62   .
V6   .   .  91   .   .   .   .   .   .   .   .   .   . 106   .   .
Bar 3
V1 123   .   .   .   .   . 103   .   .   . 114   .   .   .   .   .
V2   .   .   .  76   .   .   .   .   .   .   .   .   .   .  90   .
V3   .   .   .   . 120   .   .   .   .   .   .   . 118   .   .   .
V4   .   .   .   .   .   .   .  87   .   .   .  99   .   .   .   .
V5  48   .  62   .  48   .  62   .  48   .  62   .  48   .  62   .
V6   .   .  96   .   .   .   .   .   .   .   .   .   .   .   .   .
Bar 4
V1 120   .   .   .   .   . 108   .   .   .   . 116   .   .   .   .
V2   .   .   .  70   .   .   .   .   .   .   .   .   .  85   .   .
V3   .   .   .   . 123   .   .   .   .   .   .   . 119   .   .   .
V4   .   .   .   .   .   .   .  90   .   .   .   .   .   . 107   .
V5  48   .  62   .  48   .  62   .  48   .  62   .  48   .  62   .
V6   .   .  93   .   .   .   .   .   .   .   .   .   .   .   . 110
```

### Ion Grid

```text
Bar 1
V1 122   .   .  98   .   .   .   . 118   .   . 108   .   .   .   .
V2   .   .  88   .   .   .   .  70   .   .  82   .   .   .   .   .
V3   .   .   .   . 122   .   .   .   .   .   .   . 119   .   .  53
V4   .   .   .   .   .   .  92   .   .   .   .   .   .   . 103   .
V5  47   .  66   .  47   .  66   .  47   .  66   .  47   .  66  40
V6   .  96   .   .   .   .   .   .   .   .   .   .   . 105   .   .
Bar 2
V1 123   .   .   .   .   . 112   .   . 116   .   .   .   . 101   .
V2   .   .  86   .   .   .   .  72   .   .  91   .   .   .   .   .
V3   .   .   .   . 124   .   .   .   .   .   .   . 120   .   .   .
V4   .   .   .   .   .  86   .   .   .   .   .   .   . 105   .   .
V5  47   .  66   .  47   .  66   .  47   .  66   .  47   .  66  43
V6   .   .   .  92   .   .   .   .   .   .   . 102   .   .   .   .
```

### Orbital Break

```text
Bar 1
V1 123   .   .   .   .   . 114   .   .  99   .   .   .   .   .   .
V2   .   .   .  75   .   .   .   .   .   .   .  89   .   .   .   .
V3   .   .   .   . 121   .   .   .   .   .   .   . 119   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   .  95   .
V5  46   .  64   .  46   .  64   .  46   .  64   .  46   .  64   .
V6   .   .   .   .   .   .   .  95   .   .   .   .   .   .   . 101
Bar 2
V1 121   .   .   .   .   . 113   .   .   .   . 105   .   .   .   .
V2   .   .   .  77   .   .   .   .   .  87   .   .   .   .   .   .
V3   .  52   .   . 122   .   .   .   .   .   .   . 120   .   .   .
V4   .   .   .   .   .   .   .   .   .   .   .   .   .   . 104   .
V5  46   .  64   .  46   .  64   .  46   .  64   .  46   .  64   .
V6   .   .   .   .   .   .   .   .  91   .   .   .   .   .   .   .
Bar 3
V1 124   .   .   .   . 108   .   .   .   . 115   .   .   .   .   .
V2   .   .   .  74   .   .   .   .   .   .   .  90   .   .   .   .
V3   .   .   .   . 123   .   .   .   .   .   .   . 118   .   .  55
V4   .   .   .   .   .   .   .   .   .  85   .   .   .   .   .   .
V5  46   .  64   .  46   .  64   .  46   .  64   .  46   .  64   .
V6   .  98   .   .   .   .   .   .   .   .   .   .   . 103   .   .
Bar 4
V1 122   .   .   .   .   . 114   .   . 100   .   .   .   . 109   .
V2   .   .   .  78   .   .   .   .   .   .   .  94   .   .   .   .
V3   .   .   .   . 124   .   .   .   .   .   .   . 121   .   .   .
V4   .   .   .   .   .   .   .  92   .   . 100   .   . 109   . 103
V5  46   .  64   .  46   .  64   .  46   .  64   .  46   .  64   .
V6   .   .   .   .   .  94   .   .   .   .   .   .   .   .   . 110
```

### Neon Dispatch

```text
Bar 1
V1 124   .   .   .   .   .   .   . 119   .   .   .   .   . 108   .
V2   .   .  84   .   .   .  76   .   .   .  88   .   .   .   .   .
V3   .   .   .   . 123   .   .   .   .   .   .   . 120   .   .   .
V4   .   .   .   .   .   .   .  91   .   .   .   .   .   .   . 104
V5  48   .  63   .  48   .  63   .  48   .  63   .  48   .  63   .
V6   .   .   .   .   .  99   .   .   .   .   .   .   . 105   .   .
Bar 2
V1 123   .   .   .   .   .   .   . 120   .   . 102   .   .   .   .
V2   .   .  82   .   .   .  77   .   .   .  91   .   .   .   .  65
V3   .   .   .   . 124   .   .   .   .   .   .   . 122   .   .   .
V4   .   .   .   .   .   .   .  93   .   .   .   .   . 100   .   .
V5  48   .  63   .  48   .  63   .  48   .  63   .  48   .  63   .
V6   .   .   .   .   .  94   .   .   .   .   .   .   .   . 109   .
```
