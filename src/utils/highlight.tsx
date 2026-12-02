import React from 'react';
import { CodeLanguage } from '../data/projectFiles';

const CPP_KEYWORDS = new Set([
  'alignas', 'alignof', 'auto', 'bool', 'break', 'case', 'catch', 'char', 'class',
  'const', 'constexpr', 'const_cast', 'continue', 'default', 'delete', 'do', 'double',
  'dynamic_cast', 'else', 'enum', 'explicit', 'extern', 'false', 'float', 'for',
  'friend', 'if', 'inline', 'int', 'long', 'namespace', 'new', 'noexcept', 'nullptr',
  'operator', 'override', 'private', 'protected', 'public', 'reinterpret_cast', 'return',
  'short', 'signed', 'sizeof', 'static', 'static_cast', 'struct', 'switch', 'template',
  'this', 'throw', 'true', 'try', 'typedef', 'typename', 'union', 'unsigned', 'using',
  'virtual', 'void', 'volatile', 'while', 'uint8_t', 'uint16_t', 'uint32_t', 'int32_t',
  'size_t', 'gboolean', 'gpointer', 'TRUE', 'FALSE',
]);

const CMAKE_KEYWORDS = new Set([
  'cmake_minimum_required', 'project', 'set', 'find_package', 'find_program',
  'pkg_check_modules', 'if', 'elseif', 'else', 'endif', 'message', 'add_executable',
  'target_compile_definitions', 'target_compile_options', 'target_include_directories',
  'target_link_libraries', 'execute_process', 'separate_arguments', 'install',
]);

const BASH_KEYWORDS = new Set([
  'if', 'then', 'else', 'fi', 'set', 'echo', 'sudo', 'cmake', 'for', 'do', 'done',
]);

export function highlightLine(line: string, lang: CodeLanguage): React.ReactNode {
  if (!line) {
    return '\u00A0';
  }

  if (lang === 'markdown') {
    if (line.startsWith('#')) {
      return <span className="text-[#79c0ff] font-semibold">{line}</span>;
    }
    if (line.startsWith('```')) {
      return <span className="text-[#8b949e]">{line}</span>;
    }
    return <span className="text-[#c9d1d9]">{line}</span>;
  }

  const trimmed = line.trimStart();

  // Full-line comments
  if (lang === 'cpp' && trimmed.startsWith('//')) {
    return <span className="text-[#6e7681] italic">{line}</span>;
  }
  if ((lang === 'cmake' || lang === 'bash') && trimmed.startsWith('#')) {
    return <span className="text-[#6e7681] italic">{line}</span>;
  }

  // C++ preprocessor directives
  if (lang === 'cpp' && trimmed.startsWith('#')) {
    const match = line.match(/^(\s*#\w+)(.*)$/);
    if (match) {
      return (
        <>
          <span className="text-[#ff7b72]">{match[1]}</span>
          <span className="text-[#a5d6ff]">{match[2]}</span>
        </>
      );
    }
  }

  const tokens: React.ReactNode[] = [];
  const regex =
    lang === 'cpp'
      ? /(\/\/.*$|\/\*.*?\*\/|"(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*'|\b0x[0-9a-fA-F]+u?\b|\b\d+(?:\.\d+)?[uf]?\b|\b[A-Za-z_][A-Za-z0-9_]*\b)/g
      : /(#.*$|"(?:\\.|[^"\\])*"|\$\{[^}]+\}|\$[A-Za-z_][A-Za-z0-9_]*|\b[A-Za-z_][A-Za-z0-9_]*\b)/g;

  let lastIndex = 0;
  let match: RegExpExecArray | null;
  let keyIdx = 0;

  while ((match = regex.exec(line)) !== null) {
    if (match.index > lastIndex) {
      tokens.push(line.slice(lastIndex, match.index));
    }

    const tok = match[0];
    let cls = 'text-[#e6edf3]';

    if (tok.startsWith('//') || tok.startsWith('/*') || (lang !== 'cpp' && tok.startsWith('#'))) {
      cls = 'text-[#6e7681] italic';
    } else if (tok.startsWith('"') || tok.startsWith("'")) {
      cls = 'text-[#a5d6ff]';
    } else if (tok.startsWith('$')) {
      cls = 'text-[#ffa657]';
    } else if (/^(?:0x[0-9a-fA-F]+u?|\d+(?:\.\d+)?[uf]?)$/.test(tok)) {
      cls = 'text-[#79c0ff]';
    } else if (
      (lang === 'cpp' && CPP_KEYWORDS.has(tok)) ||
      (lang === 'cmake' && CMAKE_KEYWORDS.has(tok)) ||
      (lang === 'bash' && BASH_KEYWORDS.has(tok))
    ) {
      cls = 'text-[#ff7b72]';
    } else if (lang === 'cpp' && /^[A-Z][A-Z0-9_]{2,}$/.test(tok)) {
      cls = 'text-[#79c0ff]';
    } else if (lang === 'cpp' && (/^(WebKit|Wpe|Crummy|Fl_|EGL|GL|KeyMapper|TranslatedKey|RenderTransport|ShmFrameSnapshot)/.test(tok))) {
      cls = 'text-[#ffa657]';
    } else if (lang === 'cpp' && /^(wpe_|webkit_|gl|egl|xkb_|wl_|g_)/.test(tok)) {
      cls = 'text-[#d2a8ff]';
    }

    tokens.push(
      <span key={keyIdx++} className={cls}>
        {tok}
      </span>
    );
    lastIndex = match.index + tok.length;
  }

  if (lastIndex < line.length) {
    tokens.push(line.slice(lastIndex));
  }

  return <>{tokens}</>;
}
