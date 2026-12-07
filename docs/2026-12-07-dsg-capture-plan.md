# DSG capture plan (2026-12-07)

**Goal:** find out how to read the **gearbox oil temperature** and the **current gear** from the DSG (VCDS address 02), so they can replace the oil temperature bar. Sam approved adding the DSG to rule 3 on 2026-12-07.

This session is **listen-only**: VCDS does all the talking, and the CANable records it with macvagdiag's `can-log`. The ESP32 sends nothing.

## What we already know
- **Module:** 02E 300 062 B (DQ250, 6-speed wet clutch). It talks TP 2.0 + KWP2000, the same as the engine. From the 2026-11-13 autoscan: channel setup `200#02 C0 …`, tester sends on `760`, module answers on `300`. Its timing reply is `A1 0F CA FF 54 FF` (T1 1000 ms, T3 20 ms; slower than the engine's).
- **OBD-II is no use here.** The DSG answers OBD-II on `7E9` but only supports PIDs `01 04 05 0C 0D 30 31 41 42 49`, so nothing gear- or gearbox-related.
- **Measuring groups:** from the 02E-927-770 label file in macvagdiag's `local/` (not copied here, since it's Ross-Tech's). **Check in VCDS that this is the label file it uses for our module.**
  - **019:** transmission fluid temp (G93), control module temp, **clutch oil temp** (G509), idle status.
  - **008:** transmission input speed (G182), input shaft 1 speed (G501), input shaft 2 speed (G502), output speed.
  - **002:** selector lever position (P/R/N/D/S/tiptronic), and field 4 "selected gear". **That field shows the gear number only in tiptronic mode, and only P/R/N/D otherwise.**
- **There is no "engaged gear" field for D or S.** The firmware will have to work out the gear from group 008: in gear, the input speed matches one of the two input shafts (shaft 1 carries 1/3/5/R, shaft 2 carries 2/4/6). That shaft's speed divided by the output speed gives the gear ratio. Unlike the RPM/road-speed method, this doesn't need the tyre size. **This is a hypothesis until the capture confirms it.**

## Before leaving for the car
1. Mac VAG Diagnostic Tool: `list-ports` shows `CANable2 macvagdiag-silent-1`, and a bench `can-log --duration 5` opens in `LISTEN_ONLY` and exits 0. Remember `JAVA_HOME` must point at JDK 25.
2. CANable termination **off** (`120R` header open), `BOOT` header open.
3. Laptop with VCDS charged. Check the VCDS clock (it was wrong last time).

## Wiring
Same as 2026-11-18: OBD pigtail/splitter, CANable on pin 6 (H), pin 14 (L), pin 5 (ground). **Pin 16 not connected.** Check for frames within ~20 s of VCDS starting.

## Captures
VCDS shows up to 3 groups at once. Turn on VCDS logging (CSV) for every step: the CSV is our "right answer" for each value.

**Safety: do not touch the laptop while driving.** Either have a passenger run it, or start logging while parked and leave it running.

### Step 1: parked, engine idling (about 3 min)
- `can-log --note "dsg step1 parked groups 002 008 019"`, start VCDS, **02 Auto Trans → Measuring Blocks**, groups **002, 008, 019**. Start the VCDS log.
- **Write down the label file VCDS shows for 02** (on the module screen, "Labels: …").
- Foot on the brake, then move the lever slowly through **P → R → N → D → S → tiptronic (+ and −)**, pausing about 5 s in each.
- Stop the VCDS log, close the module (this is the `A8` we want in the capture), then stop `can-log`.

### Step 2: driving, D and S (about 10 min), ideally from a cold start
- Same groups **002, 008, 019**, a new `can-log` with the note `dsg step2 drive`.
- Drive normally in **D** through all 6 gears: some gentle acceleration (early upshifts) and one firmer run.
- A few minutes in **S** (it holds gears longer).
- From cold, the gearbox oil temperature should climb, so we can see the temperature formula work across a range rather than at one value.

### Step 3: driving in tiptronic (about 3 min)
- Same groups, new `can-log` (`dsg step3 tiptronic`).
- Shift by hand **1 → 6 and back down**, holding each gear about 10 s at a steady speed. The cluster and group 002 both show the gear here, so **this run gives the known-correct gear** to check the shaft-speed calculation against.

### Optional step 4: parked, group 009 (about 1 min)
- Group **009** (engine speed, input speed, output speed, output speed via CAN). This cross-checks that the input speed matches engine speed when the clutch is closed. Skip it if time is short.

## After the session
1. Run `capture-info` on each capture: not empty, 0 errors, timestamps cover the whole run.
2. Copy the VCDS CSVs to macvagdiag `local/vcds-logs/` with names matching the captures (`…-dsg-step1.csv` etc.). **Captures and CSVs stay in `local/`** (VIN/VCID).
3. Write down anything odd: warning lights, a `9x` from the DSG, VCDS errors.

## What the analysis has to answer
- [ ] **Temperatures (019):** which formula byte each field uses, and does the decoded value match VCDS's CSV over the whole warm-up? (Probably formula `05`, like the engine's temperatures.)
- [ ] **Gear (008):** do the shaft-speed ratios give six clean groups that match the gear from step 3? Write down the measured ratio for each gear and how the ratios behave while it's shifting.
- [ ] **Selector (002):** how P/R/N/D/S and tiptronic gears are encoded (formula byte + values), so the screen can show P, R or N instead of a gear number.
- [ ] **Channel setup:** the exact bytes VCDS sends to 02 (setup, `A0`, `10 89`, `1A 9B`, the forbidden `31 B8`, `21 xx`). We can't tell from this capture whether the DSG answers `21 xx` **without** `31 B8`; that's checked when the ESP32 first transmits (open question 11).
- [ ] **Timing:** reply time to `21 xx`, packet count per reply, keep-alive rhythm with this module (its T1 is 1000 ms).

## What happens next (not part of this session)
1. Sam approves the exact DSG request bytes for the allowlist (setup `200#02 C0 00 10 00 03 01`, `21 13` for group 019, `21 08` for group 008, maybe `21 02`).
2. Firmware: tests first, then a second TP 2.0 channel. Either the engine and DSG take turns, or the DSG gets its own reply ID; decide after the capture. Total polling stays at a few requests per second (rule 4). Gear needs ~2 reads/s to feel responsive; temperature every 5 s is plenty.
3. Screen: the oil bar becomes **DSG oil temperature**, and the gear goes in as a large single character (1–6, or P/R/N).
