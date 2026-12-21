import { useRef, useState } from 'react'
import { ArrowRight, Layers, LockKeyhole, ShieldCheck, UserPlus } from 'lucide-react'
import { useAuth } from 'react-oidc-context'
import { openManagedPage } from './auth'
import './AuthScreen.css'

export default function AuthScreen() {
  const auth = useAuth()
  const [mode, setMode] = useState<'signin' | 'register'>('signin')
  const [busy, setBusy] = useState(false)
  const lock = useRef(false)
  const [error, setError] = useState('')
  const registrationEnabled = import.meta.env.VITE_PUBLIC_SIGNUP_ENABLED === 'true'

  async function navigate(action: 'signin' | 'signup' | 'forgotPassword') {
    if (lock.current) return
    lock.current = true
    setBusy(true)
    setError('')
    try {
      if (action === 'signin') await auth.signinRedirect()
      else await openManagedPage(action)
    } catch {
      setError('Unable to connect to secure authentication. Please try again.')
      lock.current = false
      setBusy(false)
    }
  }

  return (
    <div className="app dark auth-shell">
      <main className="auth-layout">
        <section className="auth-intro">
          <div className="brand"><span className="logo"><Layers /></span><strong>TaskFlow</strong></div>
          <h1>Make work<br />flow.</h1>
          <p>A simple workspace for your priorities, deadlines and daily progress.</p>
          <div className="auth-trust"><ShieldCheck size={20} /> Your workspace, your tasks.</div>
        </section>
        <section className="panel auth-card" aria-label="Account access">
          <div className="auth-tabs" aria-label="Account action">
            <button type="button" aria-pressed={mode === 'signin'} className={mode === 'signin' ? 'selected' : ''} disabled={busy} onClick={() => { setMode('signin'); setError('') }}>Sign in</button>
            <button type="button" aria-pressed={mode === 'register'} className={mode === 'register' ? 'selected' : ''} disabled={busy} onClick={() => { setMode('register'); setError('') }}>Register</button>
          </div>
          <div className="auth-icon">{mode === 'signin' ? <LockKeyhole /> : <UserPlus />}</div>
          <h2>{mode === 'signin' ? 'Welcome back' : 'Create your account'}</h2>
          <p>{mode === 'signin' ? 'Sign in to access your personal workspace.' : 'Register with your email and verify your account to get started.'}</p>
          {(error || auth.error) && <p className="auth-error" role="alert">{error || 'Authentication was interrupted. Please try again.'}</p>}
          {mode === 'register' && !registrationEnabled && <p className="auth-notice" role="status">Public registration will be available after the secure account launch.</p>}
          <button type="button" className="primary auth-submit" disabled={busy || (mode === 'register' && !registrationEnabled)} onClick={() => void navigate(mode === 'signin' ? 'signin' : 'signup')}>
            {busy ? 'Connecting…' : mode === 'signin' ? 'Sign in securely' : 'Create account'} <ArrowRight size={18} />
          </button>
          {mode === 'signin' && <button type="button" className="auth-link" disabled={busy} onClick={() => void navigate('forgotPassword')}>Forgot password?</button>}
          <div className="auth-footer"><ShieldCheck size={16} /> Secure authentication with Amazon Cognito</div>
        </section>
      </main>
    </div>
  )
}
