# Erster Test am Ersatzthermostat

[Lokales Prüfblatt](../webapp/index.html) · [eQ-3-Anleitung, Abschnitte 8–11](https://www.eq-3.com/downloads/download/eqiva/bda/CC-RT-BLE-EQ_UM_GE_eQ-3_211207.pdf#page=1)

**Ziel** → Typ, angezeigte Version und Ausgangszustand erfassen.
Der geschlossene Ersatzkopf bleibt vom Heizkörper getrennt. Nur den Batteriefachdeckel öffnen.
Kein Anlernen, kein Reset, kein Softwareupdate. Die Hinweise gelten für CC-RT-BLE-EQ
mit dem vom Hersteller beschriebenen Startverhalten.

1. **Typ prüfen.** Modellbezeichnung ablesen. Seriennummer, QR-Code und PIN bleiben privat.
   Bei einem anderen Modell hier aufhören.
2. **Falls bereits eingeschaltet** → Aktuelle Anzeige und etwaige Fehler aufschreiben.
   Ein ausgelassenes Versionsfeld ist in Ordnung. Kein Batteriewechsel nur zum Auslesen.
   Bei ruhendem `InS` ist der Test beendet.
3. **Falls ausgeschaltet und Batterien vorhanden** → Zwei geeignete 1,5-V-AA-Alkalibatterien
   gemäß Polung einsetzen. Bei einem Wechsel nach Entnahme leerer Zellen laut Hersteller etwa
   eine Minute warten. Die Firmwareversion erscheint nur kurz. Ein kurzes Video der Anzeige
   erleichtert das Ablesen. Der serienmäßige Antrieb kann dabei von selbst anlaufen.
4. **Bei der Datumsabfrage** → Jahr, Monat, Tag, Stunde und Minute durch Drehen und jeweils
   kurzes Drücken des Stellrads einstellen. Währenddessen kann der Stift zurückfahren.
5. **Stopp bei ruhendem `InS`.** Sobald das Drehsymbol verschwunden ist, das Stellrad nicht
   erneut drücken. Dieser Druck wäre für die Adaptierfahrt `AdA` am montierten Ventil bestimmt.

Bei einem Fehlercode, unerwartetem Dauerlauf oder anderem Ablauf nur die Beobachtung festhalten.
Kein wiederholtes Anfahren und kein Druck auf den Stößel. Ohne passende Batterien genügt vorerst
die Modellangabe. Bei unbekannter Firmware keine Menüfolge erzwingen.

**Ergebnis** → Ein ruhendes `InS` ohne Fehler ist ein plausibler Ausgangszustand.
Dieser Test sagt nichts über die Funkchipversion, den echten Ventilweg oder unsere eigene Firmware aus.
Die lokale Prüfseite kann ein anonymes Textprotokoll erzeugen. Das Protokoll gehört außerhalb von Git,
zum Beispiel unter `private/`.

## English quick check

Use an unmounted CC-RT-BLE-EQ spare. Leave the electronics enclosed. For a powered device,
record the display as found. If starting a stock unit with two suitable AA alkaline cells,
note the brief version indication and expect the original motor to retract the pin.
Set date and time if prompted. **Stop when InS is steady**. Pressing the dial again would start
adaptation, which requires a mounted valve. Record unexpected behaviour without retrying.
See the [English manual, sections 8–11](https://www.eq-3.com/downloads/download/eqiva/bda/CC-RT-BLE-EQ_UM_GE_eQ-3_211207.pdf#page=2).
