#!/usr/bin/env python3
"""
gen_bundle.py - copy the ESP-IDF wpa_supplicant *internal* TLS client (TLS 1.0-1.2)
into the ChulaWiFi Arduino library, so it is compiled together with the sketch and
replaces the stock mbedTLS EAP-TLS client at link time.

  gen_bundle.py <idf>/components/wpa_supplicant <tag> <idf-version> <out-dir>

Output layout: <out-dir>/<tag>/...  (same relative paths as in wpa_supplicant)
Every bundled .c is wrapped in   #if CU_EAP_TLS_USE_<TAG> ... #endif

Part of the ChulaWiFi library.
Engineered by Dr. Natthakorn Kasamsumran (NKR)
Embedded Systems and IC Design (ESID) Research Laboratory,
Department of Electrical Engineering, Faculty of Engineering, Chulalongkorn University
"""
import os, re, sys

WPA, TAG, IDFVER, OUT = sys.argv[1], sys.argv[2], sys.argv[3], sys.argv[4]
DST = os.path.join(OUT, TAG)
CMAKE = open(os.path.join(WPA, 'CMakeLists.txt')).read()

# ------------------------------------------------------------------ include dirs
m = re.search(r'PRIV_INCLUDE_DIRS(.*?)(?:LDFRAGMENTS|REQUIRES|PRIV_REQUIRES|\))', CMAKE, re.S)
priv = [d for d in m.group(1).split() if not d.startswith('..')]
m = re.search(r'idf_component_register\([^)]*?INCLUDE_DIRS\s+(include[^\n]*)', CMAKE, re.S)
pub = m.group(1).split()
print('private include dirs:', priv)
print('public  include dirs:', pub)

# ------------------------------------------------------------------ sources
m = re.search(r'if\(CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT\)\s*set\(tls_src[^)]*\)\s*else\(\)\s*set\(tls_src(.*?)\)', CMAKE, re.S)
seeds = sorted(set(re.findall(r'"([^"]+\.c)"', m.group(1))))
print('internal TLS sources:', len(seeds))

# crypto_cipher_* exists in crypto_mbedtls.c only under CONFIG_TLS_INTERNAL_CLIENT:
# extract the file header + that block into its own source.
cm_path = 'esp_supplicant/src/crypto/crypto_mbedtls.c'
lines = open(os.path.join(WPA, cm_path)).read().split('\n')
start = next(i for i, l in enumerate(lines) if l.strip() == '#ifdef CONFIG_TLS_INTERNAL_CLIENT')
depth, end = 0, None
for i in range(start, len(lines)):
    s = lines[i].strip()
    if s.startswith('#if'):
        depth += 1
    elif s.startswith('#endif'):
        depth -= 1
        if depth == 0:
            end = i
            break
first_code = next(j for j, x in enumerate(lines) if re.match(r'^(struct|static|int|void)\b', x))
hdr_end = max(i for i in range(first_code) if lines[i].startswith(('#include', '#endif')))
cipher_src = '\n'.join(lines[:hdr_end + 1]) + '\n\n' + '\n'.join(lines[start:end + 1]) + '\n'
# weak: if an older ChulaWiFi setup (a rebuilt libwpa_supplicant.a whose crypto_mbedtls.c.obj
# already has these) is also linked, its strong copy wins instead of a duplicate-symbol error
cipher_src = re.sub(r'^(?!static)([A-Za-z][\w \*]*?)\b(crypto_cipher_\w+)\(', r'__attribute__((weak)) \1\2(', cipher_src, flags=re.M)
CIPHER = 'esp_supplicant/src/crypto/crypto_cipher_internal.c'
extra = {CIPHER: cipher_src}
seeds.append(CIPHER)

# ------------------------------------------------------------------ copy + rewrite
inc_re = re.compile(r'^(\s*#\s*include\s*)"([^"]+)"', re.M)
bundled = {}

def read(rel):
    return extra[rel] if rel in extra else open(os.path.join(WPA, rel), errors='replace').read()

def resolve(cur_rel, name):
    """IDF search order for #include "name" seen in cur_rel."""
    cand = [os.path.normpath(os.path.join(os.path.dirname(cur_rel), name))]
    cand += [os.path.normpath(os.path.join(d, name)) for d in priv]
    for c in cand:
        if os.path.isfile(os.path.join(WPA, c)) and not any(c.startswith(p + '/') for p in pub):
            return 'bundle', c
    for d in pub:
        if os.path.isfile(os.path.join(WPA, d, name)):
            return 'core', None
    return 'core', None

def process(rel):
    if rel in bundled:
        return
    bundled[rel] = None
    text = read(rel)

    def sub(mo):
        kind, target = resolve(rel, mo.group(2))
        if kind == 'core':
            return mo.group(0)
        process(target)
        new = os.path.relpath(target, os.path.dirname(rel)).replace(os.sep, '/')
        return '%s"%s"' % (mo.group(1), new)

    bundled[rel] = inc_re.sub(sub, text)

for s in seeds:
    process(s)

def up(rel):
    return '/'.join(['..'] * (rel.count('/') + 1))   # from file dir to <out-dir>

for rel, text in sorted(bundled.items()):
    path = os.path.join(DST, rel)
    os.makedirs(os.path.dirname(path), exist_ok=True)
    if rel.endswith('.c'):
        text = ('/* ChulaWiFi: ESP-IDF %s components/wpa_supplicant/%s (license: see cu_eap_tls/LICENSE-wpa_supplicant.txt).\n'
                ' * Compiled only when it matches the installed ESP32 core; see cu_eap_tls_select.h */\n'
                '#include "%s/cu_eap_tls_select.h"\n'
                '#if CU_EAP_TLS_USE_%s\n'
                '#include "%s/cu_eap_tls_defs.h"\n'
                '%s\n#endif /* CU_EAP_TLS_USE_%s */\n') % (
                    IDFVER, rel.replace('crypto_cipher_internal.c', 'crypto_mbedtls.c (internal TLS part)'),
                    up(rel), TAG.upper(), '/'.join(['..'] * rel.count('/')), text, TAG.upper())
    with open(path, 'w', newline='\n') as f:
        f.write(text)

print('bundled files: %d (%d .c)' % (len(bundled), sum(r.endswith('.c') for r in bundled)))

# ------------------------------------------------------------------ private defines -> header
body = CMAKE[CMAKE.index('target_compile_definitions(${COMPONENT_LIB} PRIVATE\n    __ets__'):]
tokens = re.findall(r'target_compile_definitions\(\$\{COMPONENT_LIB\} PRIVATE([^)]*)\)|^\s*(if|elseif)\((.*)\)\s*$|^\s*(else|endif)\(\)\s*$',
                    body, re.M)

def cond(c):
    out = []
    for t in re.findall(r'\(|\)|\w+', c):
        if t == 'NOT': out.append('!')
        elif t == 'AND': out.append('&&')
        elif t == 'OR': out.append('||')
        elif t in '()': out.append(t)
        elif t.startswith('CONFIG_'): out.append('defined(%s)' % t)
        else: return None
    return ' '.join(out)

out, stack = ['/* generated by gen_bundle.py from ESP-IDF %s components/wpa_supplicant/CMakeLists.txt */' % IDFVER], []
skip = 0
for defs, kw, c, kw2 in tokens:
    if kw in ('if', 'elseif'):
        e = cond(c)
        if kw == 'if':
            stack.append(e)
        if e is None or 'CONFIG_ESP_WIFI_MBEDTLS_TLS_CLIENT' in c:
            out.append('#if 0 /* %s(%s) */' % (kw, c) if kw == 'if' else '#elif 0')
        else:
            out.append(('#if %s' if kw == 'if' else '#elif %s') % e)
    elif kw2 == 'else':
        out.append('#else')
    elif kw2 == 'endif':
        stack.pop()
        out.append('#endif')
    else:
        for d in defs.split():
            out.append('#ifndef %s\n#define %s 1\n#endif' % (d, d))
out.append('/* the only change against the stock build: use the internal TLS client */')
for d in ('CONFIG_TLS_INTERNAL_CLIENT', 'CONFIG_TLSV11', 'CONFIG_TLSV12'):
    out.append('#define %s 1' % d)
with open(os.path.join(DST, 'cu_eap_tls_defs.h'), 'w', newline='\n') as f:
    f.write('#pragma once\n' + '\n'.join(out) + '\n')
print('defines header written')
