/* libcard CARD: _card_clear, a card's directory cleared through the BIOS.
 *
 * Adapted from psy-q-decomp's src/card/card.c
 * (https://github.com/sozud/psy-q-decomp), which is
 * Copyright (c) 2024 the psy-q-decomp contributors, MIT licence
 * (lib/psyq/LICENSES/psy-q-decomp.txt). Changes: none. */

void _new_card(void);
long _card_write(long, long, long);

long _card_clear(long chan) {
    _new_card();
    return _card_write(chan, 0x3F, 0);
}
