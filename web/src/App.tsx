import { MotionConfig } from 'motion/react'
import { useEffect, useMemo, useState, type ReactElement } from 'react'
import { DATASETS, DEFAULT_PERSONA } from './data'
import { I18nContext, makeI18n, type Lang } from './i18n'
import { Guide } from './screens/Guide'
import { Lab } from './screens/Lab'
import { Portal } from './screens/Portal'
import { Registrar } from './screens/Registrar'
import { useLiveTerm } from './session'
import { I } from './ui'

type Tab = 'portal' | 'registrar' | 'lab' | 'guide'
const TABS: { id: Tab; icon: (p: { size?: number }) => ReactElement }[] = [
  { id: 'portal', icon: I.student },
  { id: 'registrar', icon: I.registrar },
  { id: 'lab', icon: I.lab },
  { id: 'guide', icon: I.guide },
]
const BASE = import.meta.env.BASE_URL

function readHash(): Tab {
  const h = location.hash.replace('#/', '') as Tab
  return TABS.some((t) => t.id === h) ? h : 'portal'
}

export default function App() {
  const [tab, setTab] = useState<Tab>(readHash)
  // ?lang=en and ?theme=dark override the saved choice (handy for links and screenshots)
  const q = new URLSearchParams(location.search)
  const [lang, setLang] = useState<Lang>(() => (q.get('lang') as Lang) || (localStorage.getItem('lang') as Lang) || 'ar')
  const [theme, setTheme] = useState<'light' | 'dark'>(() =>
    (q.get('theme') as 'light' | 'dark') || (localStorage.getItem('theme') as 'light' | 'dark') || (matchMedia('(prefers-color-scheme: dark)').matches ? 'dark' : 'light'))
  const [persona, setPersona] = useState(DEFAULT_PERSONA)
  const [labStep, setLabStep] = useState(() => Number(q.get('step')) || 0) // ?step=N opens the lab at that step
  const i18n = useMemo(() => makeI18n(lang), [lang])
  const { t } = i18n
  const live = useLiveTerm(DATASETS[0])

  useEffect(() => {
    document.documentElement.lang = lang
    document.documentElement.dir = i18n.dir
    document.title = `${t('system')} · ${t('faculty')} · Horus University`
    localStorage.setItem('lang', lang)
  }, [lang, i18n.dir, t])
  useEffect(() => {
    document.documentElement.dataset.theme = theme
    localStorage.setItem('theme', theme)
  }, [theme])
  useEffect(() => {
    const on = () => setTab(readHash())
    addEventListener('hashchange', on)
    return () => removeEventListener('hashchange', on)
  }, [])
  const go = (id: Tab) => {
    location.hash = `/${id}`
    setTab(id)
    scrollTo({ top: 0 })
  }

  const ready = live.term
  const personaOk = ready && ready.header.students.some((s) => s.sid === persona) ? persona : ready?.header.students[0]?.sid ?? persona

  return (
    <I18nContext.Provider value={i18n}>
      <MotionConfig reducedMotion="user">
        <div className="shell">
          <header className="topbar">
            <a className="brand" href="#/portal" onClick={(e) => { e.preventDefault(); go('portal') }}>
              <img className="logo light-only" src={`${BASE}brand/hue-logo-blue.png`} alt="Horus University – Egypt" width="88" height="42" />
              <img className="logo dark-only" src={`${BASE}brand/hue-logo-white.png`} alt="Horus University – Egypt" width="88" height="42" />
              <img className="seal" src={`${BASE}brand/hue-ai-seal.png`} alt="" width="38" height="38" />
              <span className="brand-text">
                <b>{t('system')}</b>
                <small>{t('faculty')}</small>
              </span>
            </a>
            <nav className="tabs" aria-label="Main">
              {TABS.map(({ id, icon: Icon }) => (
                <a key={id} href={`#/${id}`} className={tab === id ? 'on' : ''} aria-current={tab === id ? 'page' : undefined}
                  onClick={(e) => { e.preventDefault(); go(id) }}>
                  <Icon size={18} /><span>{t(id)}</span>
                </a>
              ))}
            </nav>
            <div className="top-end">
              {ready && (tab === 'portal' || tab === 'registrar') && (
                <span className="clock-pill">{t('step')} <b className="num">{ready.frame.ts}</b></span>
              )}
              <button className="round" onClick={() => setLang(lang === 'ar' ? 'en' : 'ar')} aria-label={t('langName')}>
                <span lang={lang === 'ar' ? 'en' : 'ar'}>{lang === 'ar' ? 'EN' : 'ع'}</span>
              </button>
              <button className="round" onClick={() => setTheme(theme === 'dark' ? 'light' : 'dark')} aria-label={theme === 'dark' ? t('light') : t('dark')}>
                {theme === 'dark' ? <I.sun /> : <I.moon />}
              </button>
            </div>
          </header>

          <main>
            {(tab === 'portal' || tab === 'registrar') && !ready && (
              <div className="page"><p className="muted">{live.error ? `${t('fileError')}: ${live.error}` : t('loading')}</p></div>
            )}
            {tab === 'portal' && ready && <Portal live={live} persona={personaOk} setPersona={setPersona} />}
            {tab === 'registrar' && ready && (
              <Registrar live={live} onReset={() => void live.load(ready.source.text, ready.source.name)} />
            )}
            {tab === 'lab' && <Lab step={labStep} setStep={setLabStep} />}
            {tab === 'guide' && <Guide go={go} />}
          </main>

          <footer className="foot">
            <p>{t('disclaimer')}</p>
            <p className="muted">{t('engineNote')}</p>
          </footer>
        </div>
      </MotionConfig>
    </I18nContext.Provider>
  )
}
