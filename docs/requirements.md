# Anforderungen Pixelbot

## Funktionale Anforderungen

F01 – Der Pixelbot soll die Raumtemperatur messen.

F02 – Der Pixelbot soll die relative Luftfeuchtigkeit messen.

F03 – Der Pixelbot soll die Luftqualität erfassen.

F04 – Der Pixelbot soll die Raumhelligkeit erfassen.

F05 – Der Pixelbot soll die Messwerte in die Zustände
"gut", "noch okay" und "kritisch" einordnen.

F06 – Der Gesamtzustand soll durch ein Pixelgesicht dargestellt werden.

F07 – Der Gesamtzustand soll zusätzlich durch eine RGB-LED dargestellt werden.

F08 – Temperatur, Luftfeuchtigkeit, Luftqualität und Empfehlungen
sollen auf einem zweiten Display angezeigt werden.

F09 – Aus den Messwerten sollen Handlungsempfehlungen abgeleitet werden.

F10 – Die Messwerte und der Systemzustand sollen über MQTT übertragen werden.

F11 – Der Pixelbot soll zwischen Tag- und Nachtmodus unterscheiden können.

## Nicht-funktionale Anforderungen

NF01 – Das System soll kompakt als Tischroboter aufgebaut sein.

NF02 – Die Anzeige soll leicht verständlich sein.

NF03 – Der Zustand des Raumklimas soll ohne Fachwissen erkennbar sein.

NF04 – Das System soll modular aufgebaut und später erweiterbar sein.

NF05 – Die Sensorwerte sollen regelmäßig aktualisiert werden.

NF06 – Ein Ausfall der MQTT-Verbindung soll die lokale Anzeige nicht verhindern.

NF07 – Die Verkabelung soll innerhalb des Gehäuses möglichst geschützt sein.

NF08 – Das System soll über USB bzw. eine geeignete 5-V-Versorgung betrieben werden können.