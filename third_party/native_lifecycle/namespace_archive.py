"""Namespace the pinned Task dependency archive without changing upstream targets."""
import argparse
import hashlib
import json
import pathlib
import re
import subprocess
import tempfile


def run(command, cwd=None):
    result = subprocess.run(command, cwd=cwd, stdout=subprocess.PIPE,
                            stderr=subprocess.PIPE, text=True, timeout=60)
    if result.returncode:
        raise RuntimeError(f'{command[0]} failed ({result.returncode}): {result.stderr[-12000:]}')
    return result.stdout


def globals_in(nm, archive, defined=True):
    arguments = [nm, '-g', '--format=posix']
    if defined:
        arguments.append('--defined-only')
    output = run([*arguments, str(archive)])
    result = set()
    for line in output.splitlines():
        fields = line.split()
        if len(fields) >= 2 and re.fullmatch('[A-Za-z?]', fields[1]):
            if fields[1] not in ('U', 'w', 'v'):
                result.add(fields[0])
    return result


def main():
    parser = argparse.ArgumentParser()
    for name in ('ar', 'nm', 'objcopy', 'output', 'header'):
        parser.add_argument('--' + name, required=True)
    parser.add_argument('archives', nargs='+')
    args = parser.parse_args()
    output = pathlib.Path(args.output).resolve()
    header = pathlib.Path(args.header).resolve()
    output.parent.mkdir(parents=True, exist_ok=True)
    symbols = set()
    for archive in args.archives:
        symbols.update(globals_in(args.nm, archive))
    if not symbols or 'mbedtls_ssl_session_free' not in symbols:
        raise RuntimeError('Missing Task TLS closure')
    if 'mbedtls_psa_crypto_init_include_impl' in symbols:
        raise RuntimeError('Task must not duplicate IDF PSA startup')
    if any(symbol.startswith('onesay_task_private_') for symbol in symbols):
        raise RuntimeError('Input already namespaced')
    if any(symbol.startswith('__gnu_lto') or any(c.isspace() for c in symbol) for symbol in symbols):
        raise RuntimeError('Unsupported LTO or invalid archive symbol')
    prefix = 'onesay_task_private_'
    with tempfile.TemporaryDirectory(dir=output.parent, prefix='namespace-') as scratch:
        temporary = pathlib.Path(scratch)
        mapping = temporary / 'symbols.map'
        mapping.write_text(''.join(f'{s} {prefix}{s}\n' for s in sorted(symbols)), encoding='ascii')
        objects = []
        for index, archive in enumerate(args.archives):
            directory = temporary / str(index)
            directory.mkdir()
            members = run([args.ar, 't', archive]).splitlines()
            if len(members) != len(set(members)):
                raise RuntimeError('Duplicate archive member name')
            if any(pathlib.Path(member).name != member for member in members):
                raise RuntimeError('Unexpected archive member path')
            run([args.ar, 'x', archive], cwd=directory)
            for member in members:
                if pathlib.Path(member).name != member:
                    raise RuntimeError('Unexpected archive member path')
                source = directory / member
                renamed = directory / (str(index) + '_' + member)
                run([args.objcopy, '--redefine-syms=' + str(mapping), str(source), str(renamed)])
                objects.append(str(renamed))
        candidate = temporary / 'task.a'
        run([args.ar, 'qcD', str(candidate), *objects])
        run([args.ar, 'sD', str(candidate)])
        actual = globals_in(args.nm, candidate)
        expected = {prefix + symbol for symbol in symbols}
        if actual != expected:
            raise RuntimeError('Private definition map mismatch')
        defined_or_referenced = run([args.nm, '-g', '--format=posix', str(candidate)])
        for line in defined_or_referenced.splitlines():
            fields = line.split()
            if len(fields) >= 2 and fields[1] in ('U', 'w', 'v') and fields[0] in symbols:
                raise RuntimeError('Task private reference escaped: ' + fields[0])
        candidate.replace(output)
        header.write_text('#pragma once\n/* Only the two Task network translation units include this file. */\n' +
                          ''.join(f'#define {s} {prefix}{s}\n' for s in sorted(symbols)
                                  if re.fullmatch('[A-Za-z_][A-Za-z_0-9]*', s)), encoding='ascii')
        (output.parent / 'namespace.map').write_bytes(mapping.read_bytes())
        receipt = {'schema_version': 1, 'isolation': 'task-private-defined-symbols',
                   'symbols': len(symbols), 'objects': len(objects),
                   'archive_sha256': hashlib.sha256(output.read_bytes()).hexdigest(),
                   'namespace_header_sha256': hashlib.sha256(header.read_bytes()).hexdigest(),
                   'symbol_map_sha256': hashlib.sha256(mapping.read_bytes()).hexdigest(),
                   'source_archives': {str(p): hashlib.sha256(pathlib.Path(p).read_bytes()).hexdigest()
                                       for p in args.archives}}
        output.with_suffix('.json').write_text(json.dumps(receipt, indent=2) + '\n')
        print(json.dumps(receipt))


if __name__ == '__main__':
    main()
