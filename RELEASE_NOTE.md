# GRM Monolith 0.6.0 — A solved piano, guitar, violin, harp and sitar

## A piano built from its wires

Choose **String**, **Strike** and **Keytrack**, then raise **Piano**. Each key now plays its own wires, solved by the GRM from measured string data instead of one stretched body.

- Notes carry one to three wires with their own tension, length, core and winding, stiffness and tuning stretch across the 88 keys. The wires of a note are coupled and decay in two stages.
- Notes share a ribbed soundboard through the bridge, so one key moves the strings of the others.
- A wool felt hammer compresses, rebounds and loses energy as it does on a real action.
- Dampers cover only part of the string, with a continuous sustain pedal and free strings ringing in sympathy.
- The soundboard radiates through the lid. Use **Body** to open the lid, move to the player's side or solo the board.
- The number of modes follows each note, and the cost stays free of allocations.

## Play guitar, violin, harp and sitar

Open **Body** on a String with Keytrack on and pick a **String Set**: classical guitar, violin, wire harp or sitar. Each set uses its published tensions and scale lengths. Notes pick the string and the fingered length on their own, or choose a fixed **String Number**. Pluck or bow any set. Old sounds keep Standard / Piano.

## Bridges, jawari included

**String Bridge** follows the set or takes a guitar bridge, a sitar jawari or both. The jawari is a curved bridge where the string touches and leaves the surface, which produces the sitar's buzz. The contact is one-sided and conserves energy.

## Safer and better measured

- The engine now catches a body whose loss turns negative before it spreads through the bridge, and recovers once the body is sane again.
- Dispersion is identified back from the partials and checked against independent piano measurements.
- Level tests cover the new sets and the jawari at default force.

![GRM Monolith 0.6.0](https://github.com/innermost47/grm-monolith/raw/v0.6.0/docs/screenshot-0.5.3.png)
