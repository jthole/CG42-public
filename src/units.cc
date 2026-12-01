#include "units.h"

#include "core_globals.h"

bool cg42_replace_real_x(phloat result, int error);
void cg42_finish_number_entry();

namespace {

constexpr int slots_per_page = 6;

struct Unit {
    const char *id;
    const char *label;
    double scale;
    double absolute_zero;
    const char *precision;

    constexpr Unit(const char *id, const char *label, double scale,
                   double absolute_zero = 0, const char *precision = nullptr)
        : id(id), label(label), scale(scale), absolute_zero(absolute_zero),
          precision(precision) {}
};

struct UnitGroup {
    const char *label;
    const char *canonical;
    const Unit *units;
    int count;
    bool temperature;
};

struct Category {
    const char *id;
    const char *label;
    UnitGroup groups[slots_per_page];
    int group_count;
};

template<int count>
constexpr UnitGroup group(const char *label, const char *canonical,
                          const Unit (&units)[count], bool temperature = false)
{
    return {label, canonical, units, count, temperature};
}

template<int count>
constexpr Category category(const char *id, const char *label, const char *canonical,
                            const Unit (&units)[count], bool temperature = false)
{
    return {id, label, {group(nullptr, canonical, units, temperature)}, 1};
}

// Factors are exact definitions, expressed in binary double, unless annotated.
// SI definitions and prefixes: https://www.bipm.org/en/publications/si-brochure
// Customary definitions and derived factors: NIST SP 811, Appendix B.8/B.9.
// https://www.nist.gov/pml/special-publication-811/nist-guide-si-appendix-b-conversion-factors/nist-guide-si-appendix-b9
constexpr double inch = 0.0254;
constexpr double foot = 12 * inch;
constexpr double yard = 3 * foot;
constexpr double mile = 1609.344;
constexpr double nautical_mile = 1852;
constexpr double pound = 0.45359237;
constexpr double gravity = 9.80665;
constexpr double pound_force = pound * gravity;
constexpr double inch3 = inch * inch * inch;
constexpr double foot3 = foot * foot * foot;
// US gallon: 231 in³ (NIST Handbook 44). UK gallon: 4.54609 L
// (UK Weights and Measures Act 1985, Schedule 1).
constexpr double us_gallon = 231 * inch3;
constexpr double uk_gallon = 0.00454609;
constexpr double btu_it = 1055.05585262; // NIST SP 811, footnote 11.
constexpr double electronvolt = 1.602176634e-19;
constexpr double atmosphere = 101325;

// Menu order: canonical unit first, then SI multiples and submultiples,
// other metric or conventional units, and finally customary units.
constexpr Unit length_units[] = {
    {"m", "m", 1}, {"nm", "nm", 1e-9}, {"um", "um", 1e-6}, {"mm", "mm", 1e-3},
    {"cm", "cm", 0.01}, {"dm", "dm", 0.1}, {"km", "km", 1000}, {"angstrom", "Ang", 1e-10},
    {"in", "in", inch}, {"ft", "ft", foot}, {"yd", "yd", yard}, {"mi", "mi", mile},
    {"nmi", "nmi", nautical_mile}, {"mil", "mil", inch / 1000},
};
constexpr Unit area_units[] = {
    {"m2", "m^2", 1}, {"mm2", "mm^2", 1e-6}, {"cm2", "cm^2", 1e-4}, {"km2", "km^2", 1e6},
    {"ha", "ha", 1e4}, {"in2", "in^2", inch * inch}, {"ft2", "ft^2", foot * foot},
    {"yd2", "yd^2", yard * yard}, {"mi2", "mi^2", mile * mile},
    {"acre", "acre", 43560 * foot * foot},
};
constexpr Unit volume_units[] = {
    {"m3", "m^3", 1}, {"mm3", "mm^3", 1e-9}, {"cm3", "cm^3", 1e-6}, {"uL", "uL", 1e-9},
    {"mL", "mL", 1e-6}, {"L", "L", 1e-3}, {"hL", "hL", 0.1}, {"in3", "in^3", inch3},
    {"ft3", "ft^3", foot3}, {"yd3", "yd^3", yard * yard * yard}, {"galUS", "galUS", us_gallon},
    {"galUK", "galUK", uk_gallon}, {"qtUS", "qtUS", us_gallon / 4},
    {"qtUK", "qtUK", uk_gallon / 4}, {"ptUS", "ptUS", us_gallon / 8},
    {"ptUK", "ptUK", uk_gallon / 8}, {"ozUS", "ozUS", us_gallon / 128},
    {"ozUK", "ozUK", uk_gallon / 160},
};
constexpr Unit mass_units[] = {
    {"kg", "kg", 1}, {"ug", "ug", 1e-9}, {"mg", "mg", 1e-6}, {"g", "g", 1e-3},
    {"t", "t", 1000}, {"ct", "ct", 0.0002}, {"oz", "oz", pound / 16}, {"lb", "lb", pound},
    {"st", "st", 14 * pound}, {"tonUS", "tonUS", 2000 * pound},
    {"tonUK", "tonUK", 2240 * pound}, {"ozt", "ozt", 480 * pound / 7000},
    {"gr", "gr", pound / 7000},
};
constexpr Unit time_units[] = {
    {"s", "s", 1}, {"ns", "ns", 1e-9}, {"us", "us", 1e-6}, {"ms", "ms", 1e-3},
    {"min", "min", 60}, {"h", "h", 3600}, {"d", "d", 86400}, {"wk", "wk", 7 * 86400},
};
constexpr Unit speed_units[] = {
    {"m_s", "m/s", 1}, {"cm_s", "cm/s", 0.01}, {"km_h", "km/h", 1000.0 / 3600},
    {"ft_s", "ft/s", foot}, {"ft_min", "ft/min", foot / 60}, {"mph", "mph", mile / 3600},
    {"kn", "kn", nautical_mile / 3600},
};
constexpr Unit acceleration_units[] = {
    {"m_s2", "m/s^2", 1}, {"cm_s2", "cm/s^2", 0.01}, {"Gal", "Gal", 0.01},
    {"g0", "g0", gravity}, {"ft_s2", "ft/s^2", foot},
};
constexpr Unit force_units[] = {
    {"N", "N", 1}, {"mN", "mN", 1e-3}, {"kN", "kN", 1e3}, {"MN", "MN", 1e6},
    {"dyn", "dyn", 1e-5}, {"kgf", "kgf", gravity}, {"lbf", "lbf", pound_force},
    {"ozf", "ozf", pound_force / 16}, {"pdl", "pdl", pound * foot},
};
constexpr Unit pressure_units[] = {
    {"Pa", "Pa", 1}, {"hPa", "hPa", 1e2}, {"kPa", "kPa", 1e3},
    {"MPa", "MPa", 1e6}, {"GPa", "GPa", 1e9}, {"mbar", "mbar", 100}, {"bar", "bar", 1e5},
    {"atm", "atm", atmosphere}, {"Torr", "Torr", atmosphere / 760},
    {"mmHg", "mmHg", 133.3224, 0, "NIST SP 811 B.8, conventional, 7 significant digits"},
    {"inHg", "inHg", 3386.389, 0, "NIST SP 811 B.8, conventional, 7 significant digits"},
    {"psi", "psi", pound_force / (inch * inch)}, {"ksi", "ksi", 1000 * pound_force / (inch * inch)},
};
constexpr Unit energy_units[] = {
    {"J", "J", 1}, {"mJ", "mJ", 1e-3}, {"kJ", "kJ", 1e3}, {"MJ", "MJ", 1e6}, {"GJ", "GJ", 1e9},
    {"Wh", "Wh", 3600}, {"kWh", "kWh", 3.6e6}, {"MWh", "MWh", 3.6e9}, {"cal", "cal", 4.184},
    {"kcal", "kcal", 4184}, {"eV", "eV", electronvolt}, {"keV", "keV", 1e3 * electronvolt},
    {"MeV", "MeV", 1e6 * electronvolt}, {"erg", "erg", 1e-7}, {"btu_it", "BTU", btu_it},
    {"ft_lbf", "ft-lbf", foot * pound_force},
};
constexpr Unit power_units[] = {
    {"W", "W", 1}, {"uW", "uW", 1e-6}, {"mW", "mW", 1e-3}, {"kW", "kW", 1e3},
    {"MW", "MW", 1e6}, {"GW", "GW", 1e9}, {"PS", "PS", 75 * gravity},
    {"hp", "hp", 550 * foot * pound_force}, {"btu_it_h", "BTU/h", btu_it / 3600},
    {"ft_lbf_s", "ft-lbf/s", foot * pound_force},
};
constexpr Unit torque_units[] = {
    {"Nm", "N-m", 1}, {"mNm", "mN-m", 1e-3}, {"kNm", "kN-m", 1e3}, {"kgfm", "kgf-m", gravity},
    {"lbf_ft", "lbf-ft", pound_force * foot}, {"lbf_in", "lbf-in", pound_force * inch},
    {"ozf_in", "ozf-in", pound_force * inch / 16},
};
constexpr Unit temperature_units[] = {
    {"K", "K", 1}, {"C", "degC", 1, -273.15}, {"F", "degF", 5.0 / 9, -459.67},
    {"R", "degR", 5.0 / 9},
};
// These exact ratios use the binary Free42 core's shared approximation of pi.
constexpr Unit angle_units[] = {
    {"rad", "rad", 1}, {"deg", "deg", PI / 180}, {"arcmin", "arcmin", PI / 10800},
    {"arcsec", "arcsec", PI / 648000}, {"grad", "grad", PI / 200}, {"rev", "rev", 2 * PI},
};
constexpr Unit frequency_units[] = {
    {"Hz", "Hz", 1}, {"mHz", "mHz", 1e-3}, {"kHz", "kHz", 1e3}, {"MHz", "MHz", 1e6},
    {"GHz", "GHz", 1e9}, {"THz", "THz", 1e12}, {"rps", "rps", 1}, {"rpm", "rpm", 1.0 / 60},
};
constexpr Unit density_units[] = {
    {"kg_m3", "kg/m^3", 1}, {"g_cm3", "g/cm^3", 1000}, {"g_L", "g/L", 1},
    {"kg_L", "kg/L", 1000}, {"g_mL", "g/mL", 1000}, {"lb_ft3", "lb/ft^3", pound / foot3},
    {"lb_in3", "lb/in^3", pound / inch3}, {"lb_galUS", "lb/galUS", pound / us_gallon},
    {"lb_galUK", "lb/galUK", pound / uk_gallon},
};
// IEC binary prefixes: https://pml.nist.gov/cuu/Units/binary.html
constexpr Unit data_units[] = {
    {"bit", "bit", 1}, {"kbit", "kbit", 1e3}, {"Mbit", "Mbit", 1e6}, {"Gbit", "Gbit", 1e9},
    {"B", "B", 8}, {"kB", "kB", 8e3}, {"MB", "MB", 8e6}, {"GB", "GB", 8e9}, {"TB", "TB", 8e12},
    {"PB", "PB", 8e15}, {"KiB", "KiB", 8ULL << 10}, {"MiB", "MiB", 8ULL << 20},
    {"GiB", "GiB", 8ULL << 30}, {"TiB", "TiB", 8ULL << 40}, {"PiB", "PiB", 8ULL << 50},
};
// BIPM Principles Governing Photometry gives the SI definitions. NIST
// SP 811 B.9 (Light) confirms the customary factors. A foot-candle is
// one lumen per square international foot (FHWA Lighting Handbook).
constexpr Unit illuminance_units[] = {
    {"lx", "lx", 1}, {"mlx", "mlx", 1e-3}, {"klx", "klx", 1e3}, {"ph", "ph", 1e4},
    {"fc", "fc", 1 / (foot * foot)},
};
constexpr Unit luminous_intensity_units[] = {
    {"cd", "cd", 1}, {"mcd", "mcd", 1e-3}, {"kcd", "kcd", 1e3},
};
constexpr Unit luminous_flux_units[] = {
    {"lm", "lm", 1}, {"mlm", "mlm", 1e-3}, {"klm", "klm", 1e3},
};
// NBS Handbook 89, §II.A.13(e), gives the nit, stilb, lambert and
// apostilb relations. NBS Technical Note 910-1 gives the foot-lambert
// as 1/π cd/ft². These definitions use the binary core's shared π.
constexpr Unit luminance_units[] = {
    {"cd_m2", "cd/m^2", 1}, {"nt", "nt", 1}, {"sb", "sb", 1e4}, {"lambert", "L", 1e4 / PI},
    {"asb", "asb", 1 / PI}, {"fL", "fL", 1 / (PI * foot * foot)},
};
constexpr Category categories[] = {
    category("length", "LENG", "m", length_units),
    category("area", "AREA", "m2", area_units),
    category("volume", "VOL", "m3", volume_units),
    category("mass", "MASS", "kg", mass_units),
    category("time", "TIME", "s", time_units),
    category("speed", "SPEED", "m_s", speed_units),
    category("acceleration", "ACCEL", "m_s2", acceleration_units),
    category("force", "FORCE", "N", force_units),
    category("pressure", "PRESS", "Pa", pressure_units),
    category("energy", "ENRGY", "J", energy_units),
    category("power", "POWER", "W", power_units),
    category("torque", "TORQ", "Nm", torque_units),
    category("temperature", "TEMP", "K", temperature_units, true),
    category("angle", "ANGLE", "rad", angle_units),
    category("frequency", "FREQ", "Hz", frequency_units),
    category("density", "DENS", "kg_m3", density_units),
    category("data", "DATA", "bit", data_units),
    {"light", "LIGHT", {
        group("ILLUM", "lx", illuminance_units),
        group("INTENS", "cd", luminous_intensity_units),
        group("FLUX", "lm", luminous_flux_units),
        group("LUMIN", "cd_m2", luminance_units),
    }, 4},
};
constexpr int category_count = sizeof categories / sizeof *categories;

double convert(double input, const Unit &source, const Unit &target)
{
    // Compose the ratio first to avoid overflow through the canonical unit.
    const double ratio = source.scale / target.scale;
    if (source.absolute_zero == 0 && target.absolute_zero == 0)
        return input * ratio;
    return (input - source.absolute_zero) * ratio + target.absolute_zero;
}

} // namespace

int UnitsMenu::item_count() const
{
    if (!in_category())
        return category_count;
    const Category &current = categories[category_];
    return group_ < 0 ? current.group_count : current.groups[group_].count;
}

int UnitsMenu::page_count() const
{
    return (item_count() + slots_per_page - 1) / slots_per_page;
}

void UnitsMenu::turn_page(int step)
{
    const int pages = page_count();
    page_ = (page_ + step + pages) % pages;
}

bool UnitsMenu::back()
{
    if (!in_category())
        return false;
    clear_unit();
    if (group_ >= 0 && categories[category_].group_count > 1) {
        group_ = -1;
        page_ = 0;
    } else {
        page_ = category_ / slots_per_page;
        category_ = -1;
        group_ = -1;
    }
    return true;
}

int UnitsMenu::labels(const char *(&items)[6]) const
{
    const int first = page_ * slots_per_page;
    const int total = item_count();
    int count = 0;
    while (count < slots_per_page && first + count < total) {
        const int index = first + count;
        if (!in_category())
            items[count] = categories[index].label;
        else {
            const Category &current = categories[category_];
            items[count] = group_ < 0 ? current.groups[index].label
                                     : current.groups[group_].units[index].label;
        }
        ++count;
    }
    return count;
}

const char *UnitsMenu::unit() const
{
    return source_ < 0 ? nullptr : categories[category_].groups[group_].units[source_].label;
}

void UnitsMenu::start_entry()
{
    if (source_ >= 0 && mode_number_entry)
        cg42_finish_number_entry();
    clear_unit();
}

void UnitsMenu::select(int slot)
{
    const int target = page_ * slots_per_page + slot;
    if (target >= item_count())
        return;
    if (!in_category()) {
        category_ = target;
        group_ = categories[category_].group_count == 1 ? 0 : -1;
        page_ = 0;
        return;
    }
    if (group_ < 0) {
        group_ = target;
        page_ = 0;
        return;
    }

    const UnitGroup &current = categories[category_].groups[group_];
    if (sp < 0) {
        cg42_replace_real_x(0, ERR_TOO_FEW_ARGUMENTS);
        return;
    }
    if (stack[sp]->type != TYPE_REAL) {
        cg42_replace_real_x(0, stack[sp]->type == TYPE_STRING
            ? ERR_ALPHA_DATA_IS_INVALID : ERR_INVALID_TYPE);
        return;
    }
    const double input = reinterpret_cast<const vartype_real *>(stack[sp])->x;
    if (!isfinite(input)) {
        cg42_replace_real_x(0, ERR_INVALID_DATA);
        return;
    }
    const Unit &target_unit = current.units[target];
    const Unit &source_unit = current.units[source_ < 0 ? target : source_];
    // Compare in the source scale before arithmetic so rounding cannot
    // hide a below-boundary input or reject the exact boundary.
    if (current.temperature && input < source_unit.absolute_zero) {
        cg42_replace_real_x(0, ERR_INVALID_DATA);
        return;
    }
    if (source_ < 0) {
        source_ = target;
        return;
    }

    double result = source_ == target ? input : convert(input, source_unit, target_unit);
    int error = ERR_NONE;
    const int overflow = p_isinf(result);
    if (overflow != 0) {
        if (flags.f.range_error_ignore)
            result = overflow < 0 ? NEG_HUGE_PHLOAT : POS_HUGE_PHLOAT;
        else
            error = ERR_OUT_OF_RANGE;
    }
    if (cg42_replace_real_x(result, error))
        source_ = target;
}
