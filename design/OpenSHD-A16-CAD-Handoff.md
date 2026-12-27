# OpenSHD A16 enclosure handoff

Build a fresh, plain enclosure around A16 so the first print can test fit and assembly. Use `a16-development` at `1a1f296` as the electronics baseline. Keep the exterior simple until the internal geometry and access checks pass.

## Tool choice

Use **FreeCAD first** if Codex will drive most of the first pass. The model is a small set of repeatable operations from PCB datums, and the project already uses FreeCAD Python for STEP assembly. One script can regenerate the shell and check clearances with fewer interaction and screenshot cycles.

Use **Fusion first** if you expect to drive most of the modeling yourself or want one editable timeline through the styling phase. FreeCAD exports STEP solids that Fusion can import, but the FreeCAD feature history will stay with its original model. If switching after fit, carry over the accepted datums, dimensions and solids.

## Starting geometry

- Import the supplied `A16-dual-LED-fit.step` as a fixed reference. The [A16 CAD status](../hardware/kicad/openshd-A16/cad-status.md) records which components use envelopes, including the Samtec sockets and D14. The historical Fusion mockup is a comparison reference.
- Use the main PCB plane and mounting-hole centers as datums. Model a simple two-piece base and lid with editable wall thickness, seam, fastener seats, board standoffs and cutouts. Keep the underside allowance of 3 mm and the 17.8 mm interboard gap as trial values until the hardware stack is measured.
- Set the USB-C, CTIA TRRS and SW4 openings from A16. Include inserted plugs and the full switch sweep in the fit checks. Model adjacent windows for D12 and D14. Both point toward the same edge, with 5.4 mm center spacing. Keep the windows or light pipes adjustable.
- Reserve the battery envelope, spring travel, pack wiring and removal path. Leave room for the protected 2S pack decision. Check the Harwin insertion path, fastener access, encoder and buttons, and the fully seated Flipper at the nose.
- Preserve the 58.5 × 30.75 mm NFC coil area and allow for ferrite. Keep conductive hardware clear of the tap area. Check the Hosyond radio antenna zone independently. The RF design stays with routing.

## First-pass deliverables

Produce editable CAD, shell STEP and a printable fit-check set. Include one section through the board stack and one through the USB-C, SW4 and LED edge. Record the nominal clearances, any collisions and the dimensions that still depend on physical measurements. Fit the ports and controls first, then the battery and accessory areas. Keep the first pass on fabrication HOLD for electronics.
