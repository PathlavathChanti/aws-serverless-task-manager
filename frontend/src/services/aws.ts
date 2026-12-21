import { fromCognitoIdentityPool } from '@aws-sdk/credential-provider-cognito-identity'
import { SignatureV4 } from '@smithy/signature-v4'
import { HttpRequest } from '@smithy/protocol-http'
import { Sha256 } from '@aws-crypto/sha256-browser'

const region = import.meta.env.VITE_AWS_REGION
const poolId = import.meta.env.VITE_USER_POOL_ID
const identityPoolId = import.meta.env.VITE_IDENTITY_POOL_ID
const apiUrl = import.meta.env.VITE_API_URL

let signer: SignatureV4 | undefined
let activeToken = ''

export function configureAWS(idToken: string) {
  if (signer && activeToken === idToken) return
  const provider = fromCognitoIdentityPool({
    clientConfig: { region, maxAttempts: 3 },
    identityPoolId,
    logins: { [`cognito-idp.${region}.amazonaws.com/${poolId}`]: idToken },
  })
  type Credentials = Awaited<ReturnType<typeof provider>>
  let cached: Credentials | undefined
  let pending: Promise<Credentials> | undefined
  // One cached credential set per authenticated session; coalesce refreshes.
  const credentials = async () => {
    if (cached?.expiration && cached.expiration.getTime() > Date.now() + 60_000) return cached
    if (!pending) pending = provider().then(value => { cached = value; return value }).finally(() => { pending = undefined })
    return pending
  }
  signer = new SignatureV4({ credentials, region, service: 'execute-api', sha256: Sha256 })
  activeToken = idToken
}

export function clearAWS() {
  signer = undefined
  activeToken = ''
}

class ApiError extends Error {
  readonly status: number
  constructor(status: number, message: string) {
    super(message)
    this.status = status
  }
}

const delay = (ms: number) => new Promise<void>(resolve => setTimeout(resolve, ms))
export async function apiRequest(method: string, path: string, data?: unknown, signal?: AbortSignal) {
  const session = signer
  if (!session) throw new Error('Authentication required')
  const url = new URL(String(apiUrl).replace(/\/$/, '') + path)
  const body = data === undefined ? undefined : JSON.stringify(data)
  // Retry reads only: blind retries of POST/PUT/DELETE could duplicate mutations.
  const maxAttempts = method === 'GET' ? 3 : 1
  for (let attempt = 0; ; attempt++) {
    if (session !== signer || signal?.aborted) throw new Error('Request cancelled')
    try {
      const request = new HttpRequest({
        protocol: url.protocol,
        hostname: url.hostname,
        method,
        path: url.pathname,
        query: Object.fromEntries(url.searchParams.entries()),
        headers: { host: url.hostname, ...(body ? { 'content-type': 'application/json' } : {}) },
        body,
      })
      const signed = await session.sign(request)
      if (session !== signer || signal?.aborted) throw new Error('Request cancelled')
      const headers = new Headers(signed.headers)
      headers.delete('host')
      const timeout = AbortSignal.timeout(20_000)
      const response = await fetch(url.toString(), {
        method, headers, body, signal: signal ? AbortSignal.any([signal, timeout]) : timeout,
        cache: 'no-store',
      })
      if (!response.ok) {
        const message = response.status === 429 ? 'Service is busy. Please try again shortly.'
          : response.status === 403 ? 'Session is not authorized. Please sign in again.'
          : response.status >= 500 ? 'Service temporarily unavailable.' : `AWS API error: ${response.status}`
        throw new ApiError(response.status, message)
      }
      const text = await response.text()
      if (session !== signer || signal?.aborted) throw new Error('Request cancelled')
      return text ? JSON.parse(text) : null
    } catch (error) {
      if (session !== signer || signal?.aborted || attempt + 1 >= maxAttempts) throw error
      if (error instanceof ApiError && error.status !== 429 && error.status < 500) throw error
      await delay(250 * 2 ** attempt + Math.random() * 250)
    }
  }
}
