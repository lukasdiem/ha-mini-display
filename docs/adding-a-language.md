# Adding a language

The display ships in English and German. **A new language is one YAML file.** Everything else,
from the settings list to the font, is generated at build time.

!!! note
    The translation files land with the firmware. Paths below follow the
    [software design](design.md#33-translations-i18n).

## Steps

1. Copy `i18n/en.yml` to `i18n/<code>.yml`, using the two-letter language code
   (for example `fr.yml` for French).
2. Translate the values. Keep the keys as they are.

    ```yaml
    fr:
      alert.hood.title: "N'allumez pas la cheminée"
      laundry.min_left:
        one: "{n} minute restante"
        other: "{n} minutes restantes"
    ```

    Plural forms (`one`, `other`, and others your language needs) are handled by
    [lv_i18n](https://github.com/lvgl/lv_i18n).

3. Leave `complete: false` in the file header until every key is translated. Missing keys
   fall back to English, so a partial translation can be merged and improved later.
4. Open a pull request. CI then:
    - compiles the string tables,
    - adds the language to the on-device list and the Home Assistant select,
    - adds any new letters (é, ł, ...) to the generated fonts,
    - renders every screen in your language and **fails if any text overflows**, with
      screenshots attached so you can check the layout,
    - reports how many keys are translated.

## Writing for a 172 px wide screen

- Keep it short. German is often 30 to 40 % longer than English and still has to fit.
- Numbers and icons first, words second.
- If CI reports an overflow, shorten the string. Abbreviations that are normal in your
  language (like "Min." in German) are fine.
- Date and time formats (weekday names, day/month order) follow the language. 24 h or 12 h is
  a separate setting.

Scripts beyond Latin, Greek and Cyrillic (for example Chinese or Japanese) need much larger
fonts and are not supported yet.
