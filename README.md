# Blast Wars

Blast Wars is a single-player trading game for Game Boy Color and ModRetro Chromatic, inspired by John E. Dell's *Drug Wars*. Start in the Bronx in 1984 with $2,000, a $5,500 loan, 100 coat pockets, and 30 days. Each subway ride brings a new market and costs one day. Trading and visiting services take no time.

[Download Blast Wars 1.2 for Game Boy Color](https://github.com/AmosAnderson/blastwars/releases/download/v1.2/Blast-Wars-v1.2.gbc) · [Release notes](https://github.com/AmosAnderson/blastwars/releases/tag/v1.2) · [Previous release, 1.1](https://github.com/AmosAnderson/blastwars/releases/download/v1.1/Blast-Wars-v1.1.gbc)

![Title](build/screens-v1.2/title.png) ![The Bronx](build/screens-v1.2/bronx.png) ![Subway hint for Brooklyn](build/screens-v1.2/subway.png) ![Profit on a sale in Manhattan](build/screens-v1.2/sale.png)

## What's new in 1.2

Each neighborhood now has its own night colors. The game prepares the next skyline and menu offscreen so subway rides no longer blank the display. The terminal keeps all six quotes visible and highlights goods you own.

![Brooklyn Bridge](build/screens-v1.2/brooklyn.png) ![Coney Island](build/screens-v1.2/coney.png) ![Central Park](build/screens-v1.2/park.png)

The subway hints at each stop's usual bargain. A stop discounts its specialty by about 25% before any price spike or crash. You still have to ride to learn the actual quote.

Sell orders show average cost and estimated profit or loss for the chosen quantity. The average includes both the coat and the home stash. Subway finds cost zero. The game rounds the displayed average to the nearest dollar and uses the underlying total cost to calculate profit. Moving goods between the coat and stash keeps their cost unchanged.

Police encounters show your health and the exact cost of surrender. You keep half of each stack in your coat, rounded down, and lose 20% of your cash, rounded down. The stash stays safe.

## Where Blast Wars came from

John E. Dell wrote *Drug Wars* on a TRS-80 for his computer class at Shasta High School during the 1982–83 school year. A friend's game about trading grain gave him the idea. Dell set his market in New York and made travel part of the gamble. To find out whether another neighborhood had a better price, you had to go there. He rewrote the game for his father's IBM PC XT and shared copies with his brother and friends in 1984 and 1985. The DOS version spread through dial-up bulletin boards. [Jason Scott's interview with Dell](https://ascii.textfiles.com/archives/899)

In 1993, Jonathan Maier rewrote *Drug Wars* for his TI-82 graphing calculator and shared it with classmates. He later recalled walking past a math classroom and seeing the teacher playing it on the overhead projector. Another branch of the family, the open-source *dopewars*, brought the idea to Unix and Windows and added multiplayer. [WIRED's interviews with Dell and Maier](https://www.wired.com/story/history-drug-wars-calculator-game/) · [The dopewars project](https://dopewars.sourceforge.io/)

Blast Wars keeps Dell's central decision. Do you take today's price in the Bronx, or spend a day riding to Brooklyn while the interest on your loan ticks up? Each of the six stops has its own pixel-art skyline, and the market fits on the handheld's 160 × 144 screen.

## Play

Open the downloaded `Blast-Wars-v1.2.gbc` in a Game Boy Color emulator or load it onto a Chromatic-compatible flash cartridge. This is a color-only cartridge. The same ROM is in [build/Blast Wars v1.2.gbc](build/Blast%20Wars%20v1.2.gbc). The original `build/Blast Wars.gbc` and `build/web/` are still version 1.1.

The 1.2 browser export lives in `build/web-v1.2/`. Arrow keys move, Z is A, X is B and Enter is Start. The ModRetro preview uses P for Select. The standalone GB Studio web player uses Shift.

| Screen | Controls |
| --- | --- |
| Title | Start begins or resumes a run. Select opens the field guide. During a saved run, B offers to start over. |
| Market | Up and Down select goods. Tap Left, Right or B to switch between buying and selling. Holding a direction switches modes only once. A opens an order. |
| Order | Left and Right change the quantity by one. Up and Down change it by ten. Select toggles between one and the maximum. A fills the order and B cancels. |
| Subway | Press Start at the market. Choose another stop and press A to board. B returns without using a day. |
| Subway find | Sometimes you find goods under your seat. Street Wire shows what went into your coat for free. Press A to continue to the market. |
| Books | Press Select at the market. Use Up and Down to reach all eight entries. The Bronx offers banking, loans, a clinic, and a home stash. |
| Cash desk | Left and Right select a digit. Up and Down add or subtract its place value. Select toggles between $1 and the maximum. A signs and B cancels. |
| Home stash | Left and Right switch between storing and taking goods. A selects a quantity. Each commodity has room for 999 units. |

Debt grows 10% per ride. Bank deposits earn 5%. The loan shark lets you borrow up to $10,000 in total outstanding debt. A dash in the price column means that commodity has no local quote today. Street-wire notices announce price shocks, police, and offers. Goods in the home stash are safe during police searches.

The map marks the final ride on day 29. Day 30 skips upgrade offers. Press Start to preview your net worth, then A to settle or B to return. Cash, bank deposits and all goods in your coat and stash count at today's prices, less outstanding debt. You can leave goods unsold. The results screen compares the score with your previous best. Running out of health ends the run early and still counts toward your personal best.

## Continuing a saved run

Transactions and rides save automatically in cartridge RAM. A pending encounter resumes after a restart. Personal bests survive starting a new run.

Version 1.2 reads both earlier cartridge save formats. Keep your original battery save as a backup. If your emulator matches saves by filename, copy the save under the new ROM's name, such as `Blast-Wars-v1.2.sav` for the release download. Older builds cannot read the new save records. Goods carried over from older saves show an unknown cost until you clear that commodity from both your coat and stash. Emulator save states belong to the specific ROM that created them.

## Edit and build

Open `project.gbsproj` in GB Studio 4.3.2 or select it with the ModRetro Chromatic plugin. The Last Express scene launches the project-local native trading terminal. Its C sources are in `plugins/terminal/engine/src/core/`. Both GB Studio's ROM export and the plugin's ROM Build compile the complete game.

The indexed PNGs in `art/` are the editable pixel masters. Run `python3 tools/pack_art.py` with Pillow installed after changing them. The packer generates 2-bit tiles, tilemaps, palette attributes, and the terminal font.

Edit the native palettes and skyline color regions in `bw_color.c`. The title occupies VRAM bank 1. Bank 0 holds the font and two 78-tile slots for the current and incoming skyline.

Run `python3 tools/run_tests.py` with a C11 compiler to check trading, banking, controls, encounters, settlement and cartridge save migration. These tests run on the host. Use the compiled ROM to check display timing and input on an emulator or handheld.

## License

Blast Wars is licensed under the [MIT License](LICENSE). The bundled [binjgb emulator](build/web-v1.2/js/README.md#license) retains its own license notice.
