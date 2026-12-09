# Working on these docs

This site is built with [MkDocs](https://www.mkdocs.org/) and
[Material for MkDocs](https://squidfunk.github.io/mkdocs-material/) from the `docs/` folder,
and published to GitHub Pages by the `Docs` workflow on every push to `main`.

## Preview locally

```bash
python -m venv .venv && . .venv/bin/activate
pip install -r requirements-docs.txt
mkdocs serve
```

Then open <http://127.0.0.1:8000>. Pull requests that touch the docs are built with
`mkdocs build --strict`, so broken links fail the check.

## Adding a page

1. Add a Markdown file under `docs/`.
2. Add it to `nav:` in `mkdocs.yml`.

## Screenshots

Screens in `docs/assets/screens/` are rendered at 2x from the UI mockups. Show them with the
`screens` block, which displays them at the device's real 172 x 320 size:

```html
<div class="screens" markdown>
<figure markdown>![Clock](assets/screens/ClockStack.png)<figcaption>Clock</figcaption></figure>
</div>
```

Colors live in `docs/stylesheets/extra.css` and match the device's Midnight Teal theme.
