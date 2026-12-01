#pragma once

class UnitsMenu {
public:
    int page() const { return page_; }
    int page_count() const;
    void turn_page(int step);
    bool back();
    void clear_unit() { source_ = -1; }
    void start_entry();
    int labels(const char *(&items)[6]) const;
    const char *unit() const;
    void select(int slot);

private:
    bool in_category() const { return category_ >= 0; }
    int item_count() const;

    int category_ = -1;
    int group_ = -1;
    int page_ = 0;
    int source_ = -1;
};
