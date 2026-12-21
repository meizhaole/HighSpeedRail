"""Regression checks for the offline demo's actual packaging entry point."""
from html.parser import HTMLParser
from pathlib import Path
import tempfile
import unittest
from unittest.mock import patch

import build


class AssetTags(HTMLParser):
    def __init__(self):
        super().__init__()
        self.styles = 0
        self.scripts = 0
        self.external = []

    def handle_starttag(self, tag, attributes):
        attrs = dict(attributes)
        if tag == 'link' and attrs.get('rel') == 'stylesheet':
            self.external.append(attrs.get('href'))
        elif tag == 'style':
            self.styles += 1
        elif tag == 'script':
            self.scripts += 1
            if attrs.get('src'):
                self.external.append(attrs['src'])


class OfflineBuildTest(unittest.TestCase):
    def test_source_template_builds_a_self_contained_page(self):
        with tempfile.TemporaryDirectory() as tmp:
            out = Path(tmp) / 'demo.html'
            build.pack(out)
            html = out.read_text(encoding='utf8')
            tags = AssetTags()
            tags.feed(html)
            self.assertEqual(tags.external, [])
            self.assertEqual(tags.styles, 1)
            self.assertEqual(tags.scripts, 3)
            self.assertIn('#search-box {', html)
            self.assertIn('.grid-trip {', html)
            self.assertIn('data:image/svg+xml;base64,', html)

    def test_missing_stylesheet_refuses_to_overwrite_the_demo(self):
        with tempfile.TemporaryDirectory() as tmp:
            folder = Path(tmp)
            for asset in ('style.css', 'express.svg'):
                (folder / asset).write_bytes((build.WEB / asset).read_bytes())
            (folder / 'index.html').write_text('<html><head></head></html>', encoding='utf8')
            out = folder / 'demo.html'
            out.write_text('previous version', encoding='utf8')
            with patch.object(build, 'WEB', folder):
                with self.assertRaisesRegex(ValueError, 'style.css'):
                    build.pack(out)
            self.assertEqual(out.read_text(encoding='utf8'), 'previous version')


if __name__ == '__main__':
    unittest.main()
