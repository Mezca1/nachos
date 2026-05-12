#!/usr/bin/env python3
"""Convert a text-based PDF file into a Markdown file.

Usage:
    python pdf_to_md.py input.pdf -o output.md
"""

from __future__ import annotations

import argparse
import re
import sys
from pathlib import Path


def _normalize_text(text: str) -> str:
    """Normalize extracted PDF text for Markdown output."""
    text = text.replace("\r\n", "\n").replace("\r", "\n")
    text = re.sub(r"[ \t]+\n", "\n", text)
    text = re.sub(r"\n{3,}", "\n\n", text)
    return text.strip()


def convert_pdf_to_md(
    pdf_path: Path,
    output_path: Path,
    start_page: int,
    end_page: int,
    include_page_titles: bool,
) -> None:
    try:
        from pypdf import PdfReader
    except ImportError as exc:
        raise SystemExit(
            "Missing dependency: pypdf. Install with: pip install pypdf"
        ) from exc

    if not pdf_path.exists():
        raise SystemExit(f"Input PDF not found: {pdf_path}")

    reader = PdfReader(str(pdf_path))
    total_pages = len(reader.pages)

    if total_pages == 0:
        raise SystemExit("The PDF has no pages.")

    if start_page < 1:
        raise SystemExit("start-page must be >= 1")

    if end_page == 0:
        end_page = total_pages

    if end_page < start_page or end_page > total_pages:
        raise SystemExit(
            f"Invalid page range: {start_page}-{end_page}, total pages: {total_pages}"
        )

    lines: list[str] = [f"# {pdf_path.stem}", ""]

    for page_number in range(start_page, end_page + 1):
        page = reader.pages[page_number - 1]
        text = _normalize_text(page.extract_text() or "")

        if include_page_titles:
            lines.append(f"## Page {page_number}")
            lines.append("")

        if text:
            lines.extend(text.split("\n"))
        else:
            lines.append("_No extractable text on this page._")

        lines.append("")

    output_path.parent.mkdir(parents=True, exist_ok=True)
    output_path.write_text("\n".join(lines), encoding="utf-8")



def _build_parser() -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        description=(
            "Read text from a PDF file and save it as Markdown. "
            "Note: scanned/image-only PDFs need OCR and may not extract text."
        )
    )
    parser.add_argument("pdf", type=Path, help="Input PDF file path")
    parser.add_argument(
        "-o",
        "--output",
        type=Path,
        default=None,
        help="Output Markdown file path (default: same name as PDF with .md)",
    )
    parser.add_argument(
        "--start-page",
        type=int,
        default=1,
        help="1-based start page (default: 1)",
    )
    parser.add_argument(
        "--end-page",
        type=int,
        default=0,
        help="1-based end page, 0 means last page (default: 0)",
    )
    parser.add_argument(
        "--no-page-titles",
        action="store_true",
        help="Do not insert '## Page N' headings in output Markdown",
    )
    return parser



def main() -> int:
    parser = _build_parser()
    args = parser.parse_args()

    output_path = args.output or args.pdf.with_suffix(".md")

    convert_pdf_to_md(
        pdf_path=args.pdf,
        output_path=output_path,
        start_page=args.start_page,
        end_page=args.end_page,
        include_page_titles=not args.no_page_titles,
    )

    print(f"Markdown saved to: {output_path}")
    return 0


if __name__ == "__main__":
    sys.exit(main())
