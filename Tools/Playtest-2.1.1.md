# Seeds & Spores 2.1.1 playtest

## What changed

* Twist two fingers to turn around the garden. Pinch and pan during the same gesture. A small dead zone filters incidental rotation. Home restores the camera, including its heading.
* Tutorial framing follows rotation. Wave 5 now closes a shortcut that let bugs avoid the crossing. The camera lesson and Help explain the gesture.
* Wave 34 has 30% less health across Easy, Medium and Race. The wave book and cave use the gameplay multiplier. Boss Tests keep their original thresholds.
* Easy wave 14 has a separate 15% health trim. This was the most common first loss across 48 baseline games. Medium and Race keep their previous wave 14 stats.
* The visit controls leave more space for the crossing. Visitors cannot send home commands via shortcuts. Hidden enemies stay hidden in shared views. Race results stop combat.
* Desktop planting validates pending placements together. Tower upgrades only rebuild paths when walkability changes. Combine buffers grow in batches. Remote mesh updates only run for fresh snapshots. These are code changes without a measured device frame-rate claim.

## Unreal game runs

The editor bots used real seed rolls, wallet, legal placement, combinations, upgrades, route finding and 60 Hz combat. They bought garden quality, ranked drafts by tier and available recipes, and alternated two layouts. The wall layout starts several tiles from the crossing and builds inward. The column layout starts one column from the crossing. This is a comparison of two opening plans, not an isolated test of wall shape. The bots did not adapt placement to range, buy lives or optimise for flying waves.

### First loss by mode

Each row covers 16 starts. The counts use the first defeat only. The first Easy batch, Medium and Race include the wave 34 adjustment. Only the second Easy batch includes the extra wave 14 change. Starts use the same seed numbers, but some first losses changed across repeat trials even without tuning (15 of 42 repeats). Treat the results as descriptive. Race uses local Race rules and independent boards, with networking checked separately.

| Batch | Column median | Wall median | First losses by wave |
| --- | ---: | ---: | --- |
| Easy before | 14 | 10.5 | W4 (1), W10 (3), W11 (1), W14 (11) |
| Easy after | 14 | 8.5 | W4 (2), W7 (2), W10 (2), W11 (2), W13 (1), W14 (7) |
| Medium | 14 | 10 | W4 (1), W7 (2), W10 (2), W11 (2), W13 (1), W14 (8) |
| Race | 14 | 7.5 | W4 (1), W7 (3), W8 (4), W12 (2), W14 (6) |

All 11 Easy bots reaching wave 14 before tuning lost there. After tuning all seven that reached it still lost there. The smaller number of losses on 14 reflects earlier exits. There is no demonstrated improvement in bot survival. In the simpler path model the trim took Easy wave 14 defeats from 27 to 20 out of 32 starts. Retest with human players before any further cuts.

### Full-length stress coverage

For each mode, two initial games and 14 further starts continued after losses. After defeat, the test cleared remaining bugs and replenished 25 lives without awarding a clear bonus. Those boards can fall behind on gold. Late waves measure execution and leaks under stress. They cannot establish human win rates or a fair endgame difficulty. These 48 boards precede the extra Easy wave 14 change.

| Mode | Numbered waves run | Equal merges | Specials | Paid upgrades | Boards leaking on W1 / W14 / W34 / W35 |
| --- | ---: | ---: | ---: | ---: | --- |
| Easy | 800 | 151 | 156 | 28 | 7 / 16 / 10 / 16 |
| Medium | 800 | 136 | 124 | 12 | 7 / 16 / 16 / 16 |
| Race | 640 | 119 | 108 | 17 | 7 / 16 / 16 / 16 |

### Findings to revisit

* In each mode, seven of eight wall starts lost ten lives on wave 1. None of the eight column starts lost a life there. All 16 Race boards leaked on bosses 8 and 16 in stress testing. Only boss 16 flies. Test boss timing with adaptive layouts and human players.
* Check early placement before adding more HP reductions. Building walls away from the first lane cost lives before the maze was complete. The tutorial teaches a crossing opening.
* Watch the jump from 34 to 35. The latter has 234,567 base HP and 40 armour. Compare experienced players' gold, offensive upgrades and coverage before adjusting it. Weak post-loss boards cannot separate this spike from an underfunded garden.
* In 96 separate simplified simulations with two paths and 16 seeds per mode, the wave 34 change reduced leaks from 43 to 7 on Easy, 114 to 47 on Medium and 131 to 55 in Race. Each pair used the same board. This approximation omits legal placement, most recipes, slows, poison and splash. It measures sensitivity only.

## Repeat the checks

Run from the project directory with a current editor build. Archive the logs under Saved between batches if comparing revisions.

```powershell
./Tools/TestBalance.ps1 -Runs 16 -ProbeTail
./Tools/TestBalance.ps1 -Runs 14 -Offset 2 -FullSeries
./Tools/TestLocalVisits.ps1
python Tools/probe_sidewinder.py 16
```

The two balance commands together cover all 16 starts per mode through the final numbered wave. Hard remains disabled. No install-over-upgrade test was run.

## Visual and network checks

* Ran all six scripted tutorial waves at 1280 by 591 with touch input, forced selection recovery and a rotated camera. All 122 scripted steps finished and returned to the title. Inspected captures including the wave 5 zigzag.
* Android, phone and tablet editor layouts passed touch, menu and edge checks. These previews do not verify physical devices.
* Two independent Windows Unreal game processes connected over loopback. The owner saw the smaller visitor move with collision disabled. The visitor twisted and pinched, tapped two map destinations and returned home. The test also checked different hedge counts and home focus, zoom and yaw. This was a short live session. The long Race simulations did not run over a network.
* The content audit checked 119 models, 25 recipes, 69 upgrade links, 80 merges, eight routes and 50 wave definitions. This checks data and gameplay behaviour. It cannot rate the appearance of every animation.
* Outstanding checks include eight simultaneous players, mixed-device LAN, hardware performance, animation timing on physical devices and experienced players reaching late game without resets.
