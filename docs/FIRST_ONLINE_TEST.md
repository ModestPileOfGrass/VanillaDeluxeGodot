# First match between two homes

One page for the two of you. Takes about 20 minutes. Talk on the phone or in a voice chat while doing it.

## Before
- Both have **the same package** of Vanilla Deluxe and the USA game file. The game checks both and says so if not.
- Both connect by cable if possible. Wi-Fi works, but makes more corrections.
- Close downloads and video streams.
- When Windows asks whether Vanilla Deluxe may use the network: allow it, for private **and** public networks.

## 1. Test the connection (each alone)
Select a Game, Mario Vs. Luigi, **Test My Connection**. After about 10 seconds it says one of these:

| Answer | Meaning |
|---|---|
| Very good | Friends can reach you. **You should be the host.** |
| Good | Will probably work |
| Difficult | Works only when the other one has Very good |
| Nothing comes back | A firewall blocks the game. Allow it and test again |

Both Difficult: switch on UPnP in one router and test again, or use a phone's hotspot for one PC.

## 2. Connect
1. Host: **Create a Room**, then **Copy**. Send the text to your friend. It contains your internet address, so send it only to your friend.
2. Friend: copy the text, **Join a Room**, paste.
3. Not connected after about 5 seconds: the friend copies the **answer** and sends it back. The host pastes it in the room. Wait up to one minute.

Both should see the other's name and "Direct connection".

## 3. Play
Both press Ready, the host presses Start. Play one match to the result screen, then a second one as the other host.

Look at: Does your own character feel as fast as offline? How does the partner's jumping look? Does anything jump, vanish or sound wrong? Does "Waiting for ..." appear, and when?

## 4. Afterwards
Send both files, even when everything was fine:
- `online_log.txt` from the folder `%APPDATA%\Godot\app_userdata\Vanilla Deluxe Godot Port`. It says how the connection was made. It has no internet address of anybody, no code and no key.
- The ping that the game showed, and what you noticed with the time on the clock.

## If it does not connect
| What you see | Do this |
|---|---|
| The invitation is not complete | Copy the whole text, it begins with `VD1` |
| Another version, another game file | Both take the same package and the USA game file |
| Still trying, after a minute | Swap: the other one creates the room. Then one of you tries a phone's hotspot |
| Connected, but often "Waiting for ..." | Cable instead of Wi-Fi, stop downloads |

When both routers are of the difficult kind and IPv6 is missing, no direct way exists. Only a server that passes packets on would help then. There is none today.
