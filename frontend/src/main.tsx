import { StrictMode } from 'react'
import { createRoot } from 'react-dom/client'
import { AuthProvider, useAuth } from 'react-oidc-context'
import { authConfig } from './auth'
import { configureAWS, clearAWS } from './services/aws'
import { useEffect, useState } from 'react'
import App from './App'
import './index.css'
import './App.css'

function SecureApp() {
  const auth = useAuth()
  const token = auth.user?.id_token
  const [configuredToken, setConfiguredToken] = useState('')

  useEffect(() => {
    if (auth.isAuthenticated && token) {
      configureAWS(token)
      setConfiguredToken(token)
    } else {
      clearAWS()
      setConfiguredToken('')
    }
  }, [auth.isAuthenticated, token])

  async function logout() {
    clearAWS()
    await auth.removeUser()
    const domain = import.meta.env.VITE_COGNITO_DOMAIN
    const client = import.meta.env.VITE_USER_POOL_CLIENT_ID
    window.location.assign(
      `${domain}/logout?client_id=${client}&logout_uri=${encodeURIComponent(window.location.origin + '/')}`
    )
  }

  if (auth.isLoading) {
    return <main>Authenticating...</main>
  }

  if (!auth.isAuthenticated) {
    return (
      <div className="app dark">
        <main style={{maxWidth: 480, paddingTop: '18vh'}}>
          <section className="panel">
            <div className="eyebrow">AWS SERVERLESS WORKSPACE</div>
            <h1>TaskFlow</h1>
            <p>Securely manage your tasks in the cloud.</p>
            {auth.error && <p>Authentication failed. Please try again.</p>}
            <button className="primary"
              onClick={() => auth.signinRedirect().catch(error => { console.error(error); alert(error.message); })}>
              Sign in securely
            </button>
          </section>
        </main>
      </div>
    )
  }

  if (!token || configuredToken !== token) {
    return <main>Connecting to AWS...</main>
  }

  return (
    <>
      <div style={{
        background: '#0f172a',
        color: 'white',
        padding: '10px 24px',
        display: 'flex',
        justifyContent: 'space-between',
        alignItems: 'center'
      }}>
        <span>{String(auth.user?.profile.email ?? 'Authenticated user')}</span>
        <button className="primary" onClick={() => void logout()}>
          Sign out
        </button>
      </div>
      <App />
    </>
  )
}

createRoot(document.getElementById('root')!).render(
  <StrictMode>
    <AuthProvider {...authConfig}>
      <SecureApp />
    </AuthProvider>
  </StrictMode>
)
