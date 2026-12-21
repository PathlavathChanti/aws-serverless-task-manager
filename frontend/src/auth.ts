import { OidcClient, WebStorageStateStore } from 'oidc-client-ts'
import type { AuthProviderProps } from 'react-oidc-context'

const region = import.meta.env.VITE_AWS_REGION || 'ap-south-1'
const pool = import.meta.env.VITE_USER_POOL_ID || 'ap-south-1_pVjYQGNrj'
const clientId = import.meta.env.VITE_USER_POOL_CLIENT_ID || '5qbksrmnc1pmac5j2153bu1d7c'
export const cognitoDomain = new URL(
  import.meta.env.VITE_COGNITO_DOMAIN ||
  'https://ap-south-1pvjyqgnrj.auth.ap-south-1.amazoncognito.com'
).origin

const settings = {
  authority: `https://cognito-idp.${region}.amazonaws.com/${pool}`,
  client_id: clientId,
  redirect_uri: window.location.origin + '/',
  response_type: 'code',
  scope: 'openid email',
  stateStore: new WebStorageStateStore({ store: window.sessionStorage }),
  userStore: new WebStorageStateStore({ store: window.sessionStorage }),
}

export const authConfig: AuthProviderProps = {
  ...settings,
  automaticSilentRenew: true,
  onSigninCallback: () => {
    window.history.replaceState({}, document.title, '/')
  },
}

// Use the same OAuth state, PKCE verifier and callback as regular sign-in.
// Cognito supports opening /signup and /forgotPassword with authorize parameters.
export async function openManagedPage(page: 'signup' | 'forgotPassword') {
  const client = new OidcClient(settings)
  const request = await client.createSigninRequest({ request_type: 'si:r' })
  const url = new URL(request.url)
  if (url.origin !== cognitoDomain || url.protocol !== 'https:') {
    throw new Error('Authentication domain configuration does not match Cognito.')
  }
  url.pathname = '/' + page
  window.location.assign(url.toString())
}

export function logoutUrl() {
  const url = new URL('/logout', cognitoDomain)
  url.searchParams.set('client_id', clientId)
  url.searchParams.set('logout_uri', window.location.origin + '/')
  return url.toString()
}
