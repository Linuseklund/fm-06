# Varv

Polyrytmisk ringsequencer i webbläsaren. Varje ring är en ton med eget antal steg, så mönstret förskjuts hela tiden.

- `index.html` är hela appen, utan byggsteg.
- Sync Link använder samma protokoll som FM-06, P-800 och Ackordpad (`?sync=KOD` öppnar med koden ifylld).
- Export: MIDI (ett spår per ring) och WAV som loopar på exakta takter.
- MIDI ut kräver en webbläsare med Web MIDI, till exempel Chrome på datorn.
- Tangenter: mellanslag spelar, N ny idé, V variera, pilar flyttar vald prick, Delete tar bort.
