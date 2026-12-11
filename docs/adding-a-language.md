# Adding a language

The display ships in English and German. **A new language is one YAML file.** Everything else,
from the settings list to the font, is generated at build time.

## Steps

1. Copy `i18n/en.yml` to `i18n/<code>.yml`, using the two-letter language code
   (for example `fr.yml` for French).
2. Set the `_meta` block: `code`, `name` (in that language) and `hour24` (default time format).
   Leave `complete: false` until every key is translated. Missing keys fall back to English,
   so a partial translation can be merged and improved later.
3. Translate the values and keep the keys as they are. Values are text, lists (weekday and
   month names, same length as in English) or plural forms:

    ```yaml
    _meta:
      code: fr
      name: Français
      complete: false
      hour24: true

    clock:
      date_short: "{wd} {d} {mon}"
      waiting: En attente de l'heure

    unit:
      minutes_left:
        one: "{n} minute restante"
        other: "{n} minutes restantes"
    ```

    Words in braces, like `{n}`, are filled in by the firmware. Keep them.

4. If the code is not yet in `CODES` in `tools/i18n_gen.py`, append it at the end (never
   reorder, the number is stored on devices) and add its plural rule to `PLURAL_ONE`.
5. If the language uses letters the fonts lack, run `make fonts` (`make fonts-check` tells you).
6. Run `make sim` and look at `build/screens/index.html`, then open a pull request. CI:
    - compiles the string tables (`tools/i18n_gen.py`),
    - adds the language to the on-device list and the Home Assistant select,
    - checks the fonts contain every letter you used,
    - renders every screen in your language and **fails if any text overflows**, with
      screenshots attached so you can check the layout,
    - reports how many keys are translated, and fails only for languages marked `complete: true`.

## Writing for a 172 px wide screen

- Keep it short. German is often 30 to 40 % longer than English and still has to fit.
- Numbers and icons first, words second.
- If CI reports an overflow, shorten the string. Abbreviations that are normal in your
  language (like "Min." in German) are fine.
- Date and time formats (weekday names, day/month order) follow the language. 24 h or 12 h is
  a separate setting.

Scripts beyond Latin, Greek and Cyrillic (for example Chinese or Japanese) need much larger
fonts and are not supported yet.

The Wi-Fi setup page that opens on your phone is not part of the YAML files. Its texts are in
the `T` table at the bottom of `firmware/components/net/web/portal.html`. Add your language
there too; the page picks it from the phone's language.
