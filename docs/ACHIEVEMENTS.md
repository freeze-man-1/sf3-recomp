# Achievements

Spectral Force 3 [North America], AT-2003 (415407D3), has **40 achievements worth 25 gamerscore each, 1000 in all**.
The port reads them from your own disc's `default.xex` and unlocks them when the game awards them, as the
Xbox 360 did. They are kept on your PC only: nothing is sent to Xbox Live or anywhere else.

- **When one unlocks**, a notification shows in the bottom right corner, and the log gets a line
  `[sf3 achievements] unlocked <id>: <name>`.
- **To see them**, open the in-game menu (Escape, or Guide on a controller) and choose **Achievements**, or
  press **F7**. Locked ones are listed too.
- **Where they are kept:** `achievements/415407D3.toml` in the saves folder (`%APPDATA%\sf3-recomp\user` on
  Windows, `~/.local/share/sf3-recomp/user` on Linux, or the game's `recompdata/user` folder under RecompLauncher).
  Delete that file to lock them all again.
- **Earned before this version?** The game checks after every mission, so with a save made before achievements
  were supported, your recruits and the totals your save keeps unlock at the end of your next mission.

The names and descriptions are the game's own (English). The "How to unlock" column says it in our words,
from the Japanese text and the game's code where the English is unclear.

## Battle records

The game checks these at the end of every mission.

| # | Name | Description (the game's) | Gamerscore | How to unlock |
|---|---|---|---|---|
| 1 | Battle Formations | Performed Battle Formation 50 times | 25 | Trigger a Battle Formation (*senjin*) 50 times in all, counted over your whole game. |
| 2 | Total Enemies Defeated | Defeated 500 total enemies | 25 | Defeat 500 enemies in all, counted over your whole game. |
| 3 | Max Combo Hits | Dealt 100 hits or more in a combo during a mission | 25 | Reach a 100-hit combo in a mission. |
| 4 | Total Damage | Dealt 10,000 or more total damage in a combo during a mission | 25 | Deal 10,000 damage in total in one mission (the Japanese text counts all of the mission's damage, not one combo). |
| 5 | S Rank | Earn an S rank in a mission | 25 | Finish a mission with an S rating once. |

## Recruits

Each one unlocks when that character is in your army at the end of a mission: the game checks every member
after each mission.

| # | Name | Description (the game's) | Gamerscore | How to unlock |
|---|---|---|---|---|
| 6 | Special Character 1 | Recruited Special Character 1 | 25 | Recruit the first secret character (the Japanese name is "Unknown"). |
| 7 | Zakifon | Recruited Zakifon | 25 | Recruit Zakifon. |
| 8 | Chic | Recruited Chic | 25 | Recruit Chic. |
| 9 | Chris | Recruited Chris | 25 | Recruit Chris. |
| 10 | Langeais | Recruited Langeais | 25 | Recruit Langeais. |
| 11 | Mayura | Recruited Mayura | 25 | Recruit Mayura. |
| 12 | Sugata | Recruited Sugata | 25 | Recruit Sugata. |
| 13 | Lamia | Recruited Lamia | 25 | Recruit Lamia. |
| 14 | Orochimaru | Recruited Orochimaru | 25 | Recruit Orochimaru. |
| 15 | Rengeki | Recruited Rengeki | 25 | Recruit Rengeki. |
| 16 | Hototogisu | Recruited Hototogisu | 25 | Recruit Hototogisu. |
| 17 | Special Character II | Recruited Special Character II. | 25 | Recruit the second secret character (the Japanese name is "Unknown"). |
| 18 | Little Snow | Recruited Little Snow | 25 | Recruit Little Snow. |
| 19 | Al | Recruited Al | 25 | Recruit Al. |
| 20 | Break | Recruited Break | 25 | Recruit Break. |
| 21 | Culcha | Recruited Culcha | 25 | Recruit Culcha. |
| 22 | Regal Lily | Recruited Regal Lily | 25 | Recruit Regal Lily. |
| 23 | Lilia Ple | Recruited Lilia Ple | 25 | Recruit Lilia Ple. |
| 24 | Primrose | Recruited Primrose | 25 | Recruit Primrose. |
| 25 | Margaret | Recruited Margaret | 25 | Recruit Margaret. |
| 26 | Folt | Recruited Folt | 25 | Recruit Folt. |
| 27 | Tina | Recruited Tina | 25 | Recruit Tina. |
| 28 | Rato | Recruited Rato | 25 | Recruit Rato. |
| 29 | Rimm | Recruited Rimm | 25 | Recruit Rimm. |
| 30 | Anita | Recruited Anita | 25 | Recruit Anita. |
| 31 | Kiratt | Recruited Kiratt | 25 | Recruit Kiratt. |
| 32 | The 7th Hamaou | Recruited The 7th Hamaou | 25 | Recruit the 7th Hamaou. |
| 33 | Trick Blue | Recruited Trick Blue | 25 | Recruit Trick Blue. |
| 34 | Inuou | Recruited Inuou | 25 | Recruit Inuou. |
| 35 | Luche | Recruited Luche | 25 | Recruit Luche. |
| 36 | Gyufee II | Recruited Gyufee II | 25 | Recruit Gyufee II. |
| 37 | Shimazwei | Recruited Shimazwei | 25 | Recruit Shimazwei. |
| 38 | Malimar | Recruited Malimar | 25 | Recruit Malimar. |
| 39 | Fuya | Recruited Fuya | 25 | Recruit Fuya. |
| 40 | Nyan | Recruited Nyan | 25 | Recruit Nyan. |

## How it works

The list above is the achievement table (XACH) of the XDBF resource in the retail `default.xex`. The game awards
achievements through `XUserWriteAchievements` (0x82181C28), which its achievement queue (0x8217F878) calls with the
ids that the mission-results code (0x82167280) picked: 1 to 5 from the battle totals, 6 to 40 for the members of
your army (a table of 35 characters). ReXGlue 0.14.0 reads the XDBF, unlocks and saves each id, and shows the
notification and the list; `src/sf3_achievements.cpp` has the details and a test flag. The achievement icons come
from your disc at run time too; none are in this repository.
