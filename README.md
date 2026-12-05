# Blast Wars

Blast Wars is a single-player trading game for Game Boy Color and ModRetro Chromatic, inspired by John E. Dell's *Drug Wars*. Start in the Bronx in 1984 with $2,000, a $5,500 loan, 100 coat pockets, and 30 days. Each subway ride brings a new market and costs one day. Trading and visiting services take no time.

[Download the Blast Wars 1.1 ROM](https://github.com/AmosAnderson/blastwars/releases/download/v1.1/Blast-Wars-v1.1.gbc)

![The Blast Wars title screen beside the Bronx market on day one](build/Blast%20Wars%20preview.png)

## Where Blast Wars came from

John E. Dell wrote *Drug Wars* on a TRS-80 for his computer class at Shasta High School during the 1982–83 school year. A friend's game about trading grain gave him the idea. Dell set his market in New York and made travel part of the gamble. To find out whether another neighborhood had a better price, you had to go there. He rewrote the game for his father's IBM PC XT and shared copies with his brother and friends in 1984 and 1985. The DOS version spread through dial-up bulletin boards. [Jason Scott's interview with Dell](https://ascii.textfiles.com/archives/899)

In 1993, Jonathan Maier rewrote *Drug Wars* for his TI-82 graphing calculator and shared it with classmates. He later recalled walking past a math classroom and seeing the teacher playing it on the overhead projector. Another branch of the family, the open-source *dopewars*, brought the idea to Unix and Windows and added multiplayer. [WIRED's interviews with Dell and Maier](https://www.wired.com/story/history-drug-wars-calculator-game/) · [The dopewars project](https://dopewars.sourceforge.io/)

Blast Wars keeps Dell's central decision. Do you take today's price in the Bronx, or spend a day riding to Brooklyn while the interest on your loan ticks up? Each of the six stops has its own pixel-art skyline, and the market fits on the handheld's 160 × 144 screen.

## Play

Open the downloaded `.gbc` file in a Game Boy Color emulator or load it onto a Chromatic-compatible flash cartridge. If you cloned this repository, the ROM is also in `build/Blast Wars.gbc`. The local browser preview uses the same Game Boy controls. Arrow keys move, Z is A, X is B, Enter is Start, and Shift is Select.

| Screen | Controls |
| --- | --- |
| Title | Start begins or resumes a run. Select opens the field guide. During a saved run, B offers to start over. |
| Market | Up and Down select goods. Left, Right, or B switches between buying and selling. A opens an order. |
| Order | Left and Right change the quantity by one. Up and Down change it by ten. Select toggles between one and the maximum. A fills the order and B cancels. |
| Subway | Press Start at the market. Choose another stop and press A to board. B returns without using a day. |
| Subway find | Sometimes you find goods under your seat. Street Wire shows what went into your coat for free. Press A to continue to the market. |
| Books | Press Select at the market. Use Up and Down to reach all eight entries. The Bronx offers banking, loans, a clinic, and a home stash. |
| Cash desk | Left and Right adjust the amount by $1. Up and Down adjust by $100. Select toggles the minimum and maximum. A signs. |
| Home stash | Left and Right switch between storing and taking goods. A selects a quantity. Each commodity has room for 999 units. |

Debt grows 10% per ride. Bank deposits earn 5%. The loan shark lets you borrow up to $10,000 in total outstanding debt. A dash in the price column means that commodity has no local quote today. Street-wire notices announce price shocks, police, and offers. Goods in the home stash are safe during police searches.

On day 30, finish trading and press Start to settle. Your score includes cash, bank deposits, and the current value of your coat and stash, less outstanding debt. Running out of health ends the run early. Transactions and rides save automatically in cartridge RAM. A pending encounter resumes after a restart. Personal bests survive starting a new run.

## Edit and build

Open `project.gbsproj` in GB Studio 4.3.2 or select it with the ModRetro Chromatic plugin. The Last Express scene launches the project-local native trading terminal. Its C sources are in `plugins/terminal/engine/src/core/`. Both GB Studio's ROM export and the plugin's ROM Build compile the complete game.

The indexed PNGs in `art/` are the editable pixel masters. Run `python3 tools/pack_art.py` with Pillow installed after changing them. The packer generates 2-bit tiles, tilemaps, palette attributes, and the terminal font.
