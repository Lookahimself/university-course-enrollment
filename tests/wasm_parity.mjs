// Runs every test case and example through the WebAssembly build and compares its
// output.txt with the native engine's. usage: node tests/wasm_parity.mjs [extra input files...]
import { execFileSync } from 'node:child_process'
import { readFileSync, readdirSync, mkdtempSync } from 'node:fs'
import { join } from 'node:path'
import { tmpdir } from 'node:os'
import createEngine from '../build/enroll_node.mjs'

const root = new URL('..', import.meta.url).pathname.replace(/^\/([A-Za-z]:)/, '$1')
const exe = join(root, 'build', process.platform === 'win32' ? 'enroll.exe' : 'enroll')
const tmp = mkdtempSync(join(tmpdir(), 'parity-'))
const M = await createEngine()
const call = (fn, ...args) => M.ccall(fn, 'string', args.map(() => 'string'), args)
const inputs = [
  ...readdirSync(join(root, 'tests/cases')).map((f) => join(root, 'tests/cases', f)),
  ...readdirSync(join(root, 'examples')).map((f) => join(root, 'examples', f)),
  ...process.argv.slice(2),
]
let failed = 0
for (const file of inputs) {
  const native = join(tmp, 'native.txt')
  execFileSync(exe, [file, '-m', 'silent', '-o', native])
  const r = JSON.parse(call('sim_load', readFileSync(file, 'utf8'), file))
  if (r.error) throw new Error(`${file}: ${r.error}`)
  while (M.ccall('sim_has_next', 'number', [], [])) {
    const f = JSON.parse(call('sim_step'))
    if (f.error) throw new Error(`${file}: ${f.error}`)
  }
  // Windows text mode writes CRLF; compare content, not line endings.
  const same = call('sim_output') === readFileSync(native, 'utf8').replace(/\r\n/g, '\n')
  if (!same) failed++
  console.log(`${same ? 'same' : 'DIFF'}  ${file.split(/[\\/]/).slice(-2).join('/')}`)
}
console.log(failed ? `${failed} file(s) differ` : `WASM output identical to native on ${inputs.length} inputs`)
process.exit(failed ? 1 : 0)
