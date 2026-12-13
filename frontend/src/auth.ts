import type { AuthProviderProps } from 'react-oidc-context'

export const authConfig: AuthProviderProps = {
  authority: 'https://cognito-idp.ap-south-1.amazonaws.com/ap-south-1_pVjYQGNrj',
  client_id: '5qbksrmnc1pmac5j2153bu1d7c',
  redirect_uri: window.location.origin + '/',
  response_type: 'code',
  scope: 'openid email',
  automaticSilentRenew: true,
  onSigninCallback: () => {
    window.history.replaceState({}, document.title, '/')
  },
}
