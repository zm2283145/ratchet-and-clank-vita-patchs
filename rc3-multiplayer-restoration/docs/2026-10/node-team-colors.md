# Node-linked turret and vehicle-pad team colors

> **Dated research note.** Read [the index and current checkpoint](INDEX.md) first. Implementation proposals, hashes and runtime status below describe the dated sequence, not blanket acceptance of the latest build. Logs, screenshots, executable/disassembly inputs, game assets and device configuration cited as provenance are not distributed here.

Original behavior is team-linked. The nearby automated defenses are1A63;109F/109E are Ranger feet/torso and a separate AI system.

## Exact authored links

| Coordinator node | Node Moby | Reverse-linked1A63 turrets | Vehicle pad |
|---|---:|---|---|
|0|89|96,97,101|none|
|1|91|104,105,106|none|
|2|92|107,108,109|80 -> ship44|
|3|93|110,111,112|79 -> ship43|
|4|90|102,103|none|
|5|94|113,114|none|

Turret pvar24C stores its parentMoby index. Node89..94 class1A47 forward attachments contain crates and pads, not these turret objects; therefore the existing forward capture-notification loop cannot update turret presentation by itself. Hardware-readback level44 gameplay confirms every index and parent. Base-linked turrets95/98 and99/100 belong to lights42/41 and are outside this narrow node correction.

## PS3 presentation and allegiance fields

707348 resolves parent24C. For1A47 parents it obtains semantic owner from nodepvar2C/configA8 (7073F8..424). The original network object caches owner22C and ownerrecord28. No fabricated owner record is introduced here; existing validated private nodeowner is used.

On team change707454..49C preserves unrelated MobyBE bits and sets0x10 forblue/team0,0x08 forred/team1, clearingbothforneutral. This is an allegiance marker, not automatic targeting restoration.

The actual visible color operation is708370..380: copy parent nodeMoby78 to turretMoby78. Then708384..394 copies that value to optional turret-owned basechildpvar258. Initializer707788..858 creates class15CA and binds childB8 to theturret. This is an exact pulse copy, not a newly chosenRGB or a transferfromMoby3C.

Vehiclepads1981 are direct nodeattachments79/80. Existing arena_node_present already copies the same node78 pulse to those pads. Their capture callback8146CBBC writes requestC4/Eteam; the restored vehicle consumer handles activation separately. No additional speculative padcolor write is necessary.

## Narrow implementation

arena_node_defense_color in rc3_arena_nodes.inc runs after the existing native-style node pulse update. It validates current code/span, exact nodeclass, authored turretclass1A63/callback814C75F3, pvarbounds and reciprocal parent24C. It preserves unrelated BE bits, copies node78, and copies to an optional current-spanclass15CA child only when childB8 equals theturret. A bounded initial/team-change log reports how many turretbindings succeeded. It neither spawns childobjects nor enables stripped turret AI, collision, targeting or weapons.

Strict full canonical object compilation passed. Visible runtime team-color acceptance remains pending; logged fieldwrites alone are not proof of final shader appearance. Existing Hovership/type1 uses nativeRGB setter810B42F0/Moby3C (ordinary renderer constant1F), while node/pad/turret pulse78 uses constant23. These distinct original channels must not be interchanged to compensate for unverified materials.
