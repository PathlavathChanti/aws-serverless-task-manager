import { StrictMode } from 'react'
import { createRoot } from 'react-dom/client'
import { AuthProvider, useAuth } from 'react-oidc-context'
import { authConfig, logoutUrl } from './auth'
import AuthScreen from './AuthScreen'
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
    window.location.assign(logoutUrl())
  }

  if (auth.isLoading) {
    return <main>Authenticating...</main>
  }

  if (!auth.isAuthenticated) {
    return <AuthScreen />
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
      <App key={auth.user?.profile.sub} />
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
