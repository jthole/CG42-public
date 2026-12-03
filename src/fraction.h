#ifndef CG50_FRACTION_H
#define CG50_FRACTION_H

void reset_fraction_ui();
bool fraction_entry_active();
bool fraction_key(int key, bool shifted);
void fraction_panel();
bool fraction_text(char (&text)[23]);

#endif
