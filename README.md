# Blast Wars

A single-player Game Boy Color trading game inspired by John E. Dell's *Drug Wars*. Start in the Bronx in 1984 with $2,000, a $5,500 loan, 100 coat pockets, and 30 days. Each subway ride brings a new market and costs one day. Trading and visiting services take no time.

## Play

Load `build/Blast Wars.gbc` in a Game Boy Color emulator or on a Chromatic-compatible flash cartridge. The local browser preview uses the same Game Boy controls. Arrow keys move, Z is A, X is B, Enter is Start, and Shift is Select.

| Screen | Controls |
| --- | --- |
| Title | Start begins or resumes a run. Select opens the field guide. During a saved run, B offers to start over. |
| Market | Up and Down select goods. Left, Right, or B switches between buying and selling. A opens an order. |
| Order | Left and Right change the quantity by one. Up and Down change it by ten. Select toggles between one and the maximum. A fills the order and B cancels. |
| Subway | Press Start at the market. Choose another stop and press A to board. B returns without using a day. |
| Books | Press Select at the market. Use Up and Down to reach all eight entries. The Bronx offers banking, loans, a clinic, and a home stash. |
| Cash desk | Left and Right adjust the amount by $1. Up and Down adjust by $100. Select toggles the minimum and maximum. A signs. |
| Home stash | Left and Right switch between storing and taking goods. A selects a quantity. Each commodity has room for 999 units. |

Debt grows 10% per ride. Bank deposits earn 5%. The loan shark lets you borrow up to $10,000 in total outstanding debt. A dash in the price column means that commodity has no local quote today. Street-wire notices announce price shocks, police, and offers. Goods in the home stash are safe during police searches.

On day 30, finish trading and press Start to settle. Your score includes cash, bank deposits, and the current value of your coat and stash, less outstanding debt. Running out of health ends the run early. Transactions and rides save automatically in cartridge RAM. A pending encounter resumes after a restart. Personal bests survive starting a new run.

## Edit and build

Open `project.gbsproj` in GB Studio 4.3.2 or select it with the ModRetro Chromatic plugin. The Last Express scene launches the project-local native trading terminal. Its C sources are in `plugins/terminal/engine/src/core/`. Both GB Studio's ROM export and the plugin's ROM Build compile the complete game.

The indexed PNGs in `art/` are the editable pixel masters. Run `python3 tools/pack_art.py` with Pillow installed after changing them. The packer generates 2-bit tiles, tilemaps, palette attributes, and the terminal font.
