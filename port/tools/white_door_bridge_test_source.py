"""Extract the actual native Star bridge for an x86 argument-order regression."""
import argparse
from pathlib import Path

SYMBOL = '_ZN8daStar_c19func_ov002_020e7090Ei'


def wrapper(source):
    anchor = 'void ' + SYMBOL + '('
    if source.count(anchor) != 1:
        raise ValueError('Expected exactly one native white-door Star bridge')
    start = source.index(anchor)
    opening = source.index('{', start)
    depth = 0
    for end in range(opening, len(source)):
        depth += (source[end] == '{') - (source[end] == '}')
        if depth == 0:
            return source[start:end + 1] + '\n'
    raise ValueError('Unterminated native white-door Star bridge')


def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('source', type=Path)
    parser.add_argument('output', type=Path)
    args = parser.parse_args()
    text = '// Verbatim native bridge; the test supplies the receiving method.\n' + wrapper(args.source.read_text(encoding='utf-8'))
    args.output.parent.mkdir(parents=True, exist_ok=True)
    if not args.output.exists() or args.output.read_text(encoding='utf-8') != text:
        args.output.write_text(text, encoding='utf-8')


if __name__ == '__main__':
    main()
