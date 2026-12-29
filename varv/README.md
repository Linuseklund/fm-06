# Varv

Polyrytmisk ringsequencer i webbläsaren. Varje ring är en ton med eget antal steg, så mönstret förskjuts hela tiden.

- `index.html` är hela appen, utan byggsteg.
- Två vyer av skivan: toner och trummor. Ringar kan följa en ackordföljd på fyra ackord.
- Leder Varv en Sync Link-session skickas mönstret till andra Varv-flikar, som spelar exakt samma toner (t.ex. en Mac med MIDI ut till Logic). Meddelandet `varv` ignoreras av de andra apparna.
- Sync Link använder samma protokoll som FM-06, P-800 och Ackordpad (`?sync=KOD` öppnar med koden ifylld).
- Export: MIDI (ett spår per ring) och WAV som loopar på exakta takter.
- MIDI ut kräver en webbläsare med Web MIDI, till exempel Chrome på datorn.
- Tangenter: mellanslag spelar, N ny idé, V variera. På skivan: pil upp/ner väljer ring, Enter nästa prick, + lägger till, pilar flyttar och ändrar styrka, Delete tar bort.
