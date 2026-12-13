"""Check local links and raster images in the root README without network access."""

from html.parser import HTMLParser
from pathlib import Path
from urllib.parse import unquote, urlsplit

from markdown_it import MarkdownIt
from PIL import Image


class ReadmeChecker(HTMLParser):
    def handle_starttag(self, tag, attrs):
        if tag not in ("a", "img"):
            return
        target = dict(attrs).get("src" if tag == "img" else "href")
        if not target:
            if tag == "img":
                raise ValueError("README image has no source")
            return
        url = urlsplit(target)
        if url.scheme or url.netloc or not url.path:
            return

        path = Path(unquote(url.path).lstrip("/"))
        if not path.resolve().is_relative_to(Path.cwd()) or not path.exists():
            raise ValueError(f"Broken README {tag} target: {target}")
        if tag == "img" and path.suffix.lower() != ".svg":
            with Image.open(path) as image:
                image.load()
        print(f"OK: {target}")


if __name__ == "__main__":
    # Render first so examples inside code blocks are ignored.
    checker = ReadmeChecker()
    checker.feed(MarkdownIt().render(Path("README.md").read_text(encoding="utf-8")))
    checker.close()
