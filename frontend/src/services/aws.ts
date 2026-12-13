import { fromCognitoIdentityPool } from '@aws-sdk/credential-provider-cognito-identity'
import { SignatureV4 } from '@smithy/signature-v4'
import { HttpRequest } from '@smithy/protocol-http'
import { Sha256 } from '@aws-crypto/sha256-browser'

const region = import.meta.env.VITE_AWS_REGION
const poolId = import.meta.env.VITE_USER_POOL_ID
const identityPoolId = import.meta.env.VITE_IDENTITY_POOL_ID
const apiUrl = import.meta.env.VITE_API_URL

let signer: SignatureV4 | undefined

export function configureAWS(idToken: string) {
  const credentials = fromCognitoIdentityPool({
    clientConfig: { region },
    identityPoolId,
    logins: {
      [`cognito-idp.${region}.amazonaws.com/${poolId}`]: idToken,
    },
  })

  signer = new SignatureV4({
    credentials,
    region,
    service: 'execute-api',
    sha256: Sha256,
  })
}

export function clearAWS() {
  signer = undefined
}

export async function apiRequest(
  method: string,
  path: string,
  data?: unknown
) {
  if (!signer) throw new Error('Authentication required')

  const url = new URL(apiUrl + path)
  const body = data === undefined ? undefined : JSON.stringify(data)

  const request = new HttpRequest({
    protocol: url.protocol,
    hostname: url.hostname,
    method,
    path: url.pathname,
    headers: {
      host: url.hostname,
      ...(body ? { 'content-type': 'application/json' } : {}),
    },
    body,
  })

  const signed = await signer.sign(request)
  const headers = new Headers(signed.headers)
  headers.delete('host')

  const response = await fetch(url.toString(), {
    method,
    headers,
    body,
  })

  if (!response.ok) {
    throw new Error(`AWS API error: ${response.status}`)
  }

  const text = await response.text()
  return text ? JSON.parse(text) : null
}
