# Adding a language

1. Copy `i18n/en.yml` to `i18n/<code>.yml` (e.g. `fr.yml`) and translate the values.
   Set `_meta.code`, `_meta.name` (in that language) and `_meta.hour24`.
   Leave `complete: false` until every key is translated; missing keys show English.
2. If the code is new to `CODES` in `tools/i18n_gen.py`, append it at the end (never
   reorder: the number is stored on devices) and add its plural rule to `PLURAL_ONE`.
3. Run `make fonts` if the language uses letters the fonts lack (`make fonts-check` says so).
4. Run `make sim` and look at `build/screens/index.html`. CI fails if any text does not fit.

Everything else (language enum, string tables, the list in settings and in Home
Assistant) is generated from the files present.
