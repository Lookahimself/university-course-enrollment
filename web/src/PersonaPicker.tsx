// "Browse as": a themed listbox instead of the native <select>, whose option list
// cannot be styled in dark mode on Windows. Grouped by level, searchable, keyboard-friendly.
import { AnimatePresence, motion } from 'motion/react'
import { useEffect, useMemo, useRef, useState } from 'react'
import type { Level, StudentInfo } from './engine'
import { useI18n } from './i18n'
import { I, Initials } from './ui'

const ORDER: Level[] = ['Senior', 'Junior', 'Sophomore', 'Freshman']

export function PersonaPicker({ students, value, onChange }: { students: StudentInfo[]; value: string; onChange: (sid: string) => void }) {
  const { t, student, level, lang } = useI18n()
  const [open, setOpen] = useState(false)
  const [query, setQuery] = useState('')
  const [active, setActive] = useState(0)
  const root = useRef<HTMLDivElement>(null)
  const search = useRef<HTMLInputElement>(null)
  const current = students.find((s) => s.sid === value) ?? students[0]

  const list = useMemo(() => {
    const q = query.trim().toLowerCase()
    return ORDER.flatMap((l) => students.filter((s) => s.level === l))
      .filter((s) => !q || s.sid.toLowerCase().includes(q) || student(s.sid).toLowerCase().includes(q))
  }, [students, query, student])

  useEffect(() => {
    if (!open) return
    const close = (e: PointerEvent) => { if (!root.current?.contains(e.target as Node)) setOpen(false) }
    addEventListener('pointerdown', close)
    search.current?.focus()
    return () => removeEventListener('pointerdown', close)
  }, [open])

  const choose = (sid: string) => { onChange(sid); setOpen(false); setQuery('') }
  const onKey = (e: React.KeyboardEvent) => {
    if (e.key === 'Escape') setOpen(false)
    if (e.key === 'ArrowDown') { e.preventDefault(); setActive((a) => Math.min(list.length - 1, a + 1)) }
    if (e.key === 'ArrowUp') { e.preventDefault(); setActive((a) => Math.max(0, a - 1)) }
    if (e.key === 'Enter' && list[active]) { e.preventDefault(); choose(list[active].sid) }
  }

  return (
    <div className="persona" ref={root} onKeyDown={onKey}>
      <span className="persona-label">{t('browseAs')}</span>
      <button className="persona-btn" aria-haspopup="listbox" aria-expanded={open} onClick={() => { setOpen(!open); setActive(0) }}>
        <Initials sid={current.sid} tone="me" />
        <span className="persona-name">
          <b>{student(current.sid)}</b>
          <small><bdi className="num">{current.sid}</bdi> · {level(current.level)}</small>
        </span>
        <svg width="14" height="14" viewBox="0 0 20 20" fill="none" stroke="currentColor" strokeWidth="1.8" aria-hidden="true" className={open ? 'up' : ''}><path d="M5 8l5 5 5-5" /></svg>
      </button>
      <AnimatePresence>
        {open && (
          <motion.div className="persona-pop" initial={{ opacity: 0, y: -6, scale: 0.98 }} animate={{ opacity: 1, y: 0, scale: 1 }} exit={{ opacity: 0, y: -4 }} transition={{ duration: 0.16, ease: 'easeOut' }}>
            <label className="persona-search">
              <svg width="16" height="16" viewBox="0 0 20 20" fill="none" stroke="currentColor" strokeWidth="1.6" aria-hidden="true"><circle cx="9" cy="9" r="5.5" /><path d="M13 13l4 4" /></svg>
              <input ref={search} value={query} onChange={(e) => { setQuery(e.target.value); setActive(0) }}
                placeholder={lang === 'ar' ? 'ابحث بالاسم أو الرقم' : 'Search name or ID'} aria-label={t('browseAs')} />
            </label>
            <ul role="listbox" aria-label={t('browseAs')}>
              {list.map((s, i) => {
                const head = i === 0 || list[i - 1].level !== s.level
                return (
                  <li key={s.sid} role="presentation">
                    {head && <span className="persona-group">{level(s.level)}</span>}
                    <button role="option" aria-selected={s.sid === current.sid} className={`${i === active ? 'active' : ''} ${s.sid === current.sid ? 'chosen' : ''}`}
                      onMouseEnter={() => setActive(i)} onClick={() => choose(s.sid)}>
                      <Initials sid={s.sid} tone={s.sid === current.sid ? 'me' : 'ok'} />
                      <span>{student(s.sid)}</span>
                      <bdi className="num muted">{s.sid}</bdi>
                      <span className="num muted small">{s.gpa.toFixed(2)}</span>
                      {s.sid === current.sid ? <I.check size={15} /> : <span />}
                    </button>
                  </li>
                )
              })}
              {list.length === 0 && <li className="muted small persona-empty">{lang === 'ar' ? 'لا يوجد طالب بهذا الاسم' : 'No student matches'}</li>}
            </ul>
          </motion.div>
        )}
      </AnimatePresence>
    </div>
  )
}
