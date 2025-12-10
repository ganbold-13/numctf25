const express = require('express');
const fetch = require('node-fetch');
const path = require('path');

const app = express();
const PORT = 8080;

app.use(express.json());
app.use(express.urlencoded({ extended: true }));
app.use(express.static('public'));

// Main page
app.get('/', (req, res) => {
  res.sendFile(path.join(__dirname, 'public', 'index.html'));
});

// Open Redirect vulnerability - URL shortener/redirect feature
function handleRedirect(req, res) {
  // Support both query params (GET) and body (POST)
  const redirectUrl = req.query.url || (req.body && req.body.url);
  // Use 307 to preserve HTTP method, or 302 for GET conversion
  const statusCode = parseInt(req.query.status) || 307;
  
  if (!redirectUrl) {
    return res.status(400).json({ 
      error: 'Missing redirect parameter'
    });
  }

  try {
    const parsedUrl = new URL(redirectUrl);
    console.log(`[Redirect] ${statusCode} Redirecting to: ${redirectUrl}`);
    res.redirect(statusCode, redirectUrl);
  } catch (error) {
    console.log(`[Redirect] Parse failed, redirecting anyway: ${redirectUrl}`);
    res.redirect(statusCode, redirectUrl);
  }
}

app.get('/api/redirect', handleRedirect);
app.post('/api/redirect', handleRedirect);

// Whitelisted domains for fetching
const ALLOWED_DOMAINS = [
  'example.com',
  'netconf.num.edu.mn'
];

// URL validation function with whitelist
function isAllowedUrl(urlString) {
  try {
    const parsed = new URL(urlString);
    const hostname = parsed.hostname.toLowerCase();
    
    // Check against whitelist - only validates initial URL
    // Vulnerability: Does NOT check redirect destinations!
    // Bypass: Use httpbin.org/redirect-to?url=http://internal:3000
    // node-fetch follows redirects by default
    console.log(`[hostname] ${hostname}`);
    return ALLOWED_DOMAINS.some(domain => {
      return hostname === domain || hostname.endsWith('.' + domain);
    });
  } catch {
    return false;
  }
}

// Fetch endpoint with "whitelist protection"
app.post('/api/fetch', async (req, res) => {
  const { url, method = 'GET', body, headers = {} } = req.body;
  
  if (!url) {
    return res.status(400).json({ error: 'URL is required' });
  }

  // Protocol check
  if (!url.startsWith('http://') && !url.startsWith('https://')) {
    return res.status(400).json({ error: 'Invalid URL format' });
  }

  // Whitelist check (bypassable)
  if (!isAllowedUrl(url)) {
    return res.status(403).json({ 
      error: 'Domain not allowed',
      message: 'Only whitelisted domains can be fetched'
    });
  }

  try {
    console.log(`[Fetch] ${method} ${url}`);
    
    const fetchOptions = {
      method: method.toUpperCase(),
      headers: {
        'User-Agent': 'URLFetchBot/1.0',
        ...headers
      },
      timeout: 10000,
    };
    console.log(`[body] ${body}`);
    if (body && ['POST', 'PUT', 'PATCH'].includes(method.toUpperCase())) {
      fetchOptions.body = body;
      if (!fetchOptions.headers['Content-Type']) {
        fetchOptions.headers['Content-Type'] = 'application/json';
      }
    }
    console.log(`[fetchOptions] ${JSON.stringify(fetchOptions)}`);
    const response = await fetch(url, fetchOptions);
    const text = await response.text();

    console.log(`[text] ${text}`);

    res.json({
      success: true,
      status: response.status,
      statusText: response.statusText,
      headers: Object.fromEntries(response.headers.entries()),
      body: text
    });

  } catch (error) {
    console.error(`[Fetch Error] ${error.message}`);
    res.status(500).json({ 
      error: 'Failed to fetch URL',
      details: error.message 
    });
  }
});

// Health check
app.get('/health', (req, res) => {
  res.json({ status: 'ok', service: 'url-preview-service' });
});

app.listen(PORT, '0.0.0.0', () => {
  console.log(`URL Preview Service running on port ${PORT}`);
});

