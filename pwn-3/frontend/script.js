// Simple Notes App
const textInput = document.getElementById('text-input');
const submitBtn = document.getElementById('submit-btn');
const outputArea = document.getElementById('output-area');
const opButtons = document.querySelectorAll('.op-btn');

let currentOp = 'write';

// Load initial content (read operation)
const loadInitialContent = async () => {
    try {
        const response = await fetch('/read', {
            method: 'GET'
        });
        const data = await response.json();
        
        if (response.ok) {
            outputArea.textContent = data.output || data.message || 'No content found';
        } else {
            outputArea.textContent = `Error: ${data.detail || data.error || 'Failed to load content'}`;
        }
    } catch (error) {
        outputArea.textContent = `Network Error: ${error.message}`;
    }
};

// Handle operation button clicks
opButtons.forEach(btn => {
    btn.addEventListener('click', () => {
        // Remove active class from all buttons
        opButtons.forEach(b => b.classList.remove('active'));
        // Add active class to clicked button
        btn.classList.add('active');
        // Set current operation
        currentOp = btn.dataset.op;
        
        // Update placeholder
        const placeholders = {
            'write': 'Type your note here...',
            'format': 'Type content to format...'
        };
        textInput.placeholder = placeholders[currentOp];
    });
});

// Handle submit
submitBtn.addEventListener('click', async () => {
    // Show loading
    outputArea.textContent = 'Thinking...';
    
    try {
        let response;
        
        if (currentOp === 'write') {
            const text = textInput.value.trim();
            if (!text) {
                outputArea.textContent = 'Error: Please enter some text to write.';
                return;
            }
            // POST request for write operation
            response = await fetch('/write', {
                method: 'POST',
                headers: { 'Content-Type': 'application/json' },
                body: JSON.stringify({ input_data_b64: btoa(`${text}`) })
            });
        } else if (currentOp === 'format') {
            // GET request to /format endpoint
            response = await fetch('/format', {
                method: 'GET'
            });
        }
        
        const data = await response.json();
        
        if (response.ok) {
            if (currentOp === 'write') {
                // After successful write, reload the content
                outputArea.textContent = 'Write successful! Loading updated content...';
                await loadInitialContent();
            } else {
                outputArea.textContent = atob(data.output) || data.message || 'Success!';
            }
        } else {
            outputArea.textContent = `Error: ${data.detail || data.error || 'Unknown error'}`;
        }
    } catch (error) {
        outputArea.textContent = `Network Error: ${error.message}`;
    }
});

// Initialize the app
document.addEventListener('DOMContentLoaded', () => {
    // Set first button as active
    if (opButtons.length > 0) {
        opButtons[0].classList.add('active');
    }
    // Load initial content
    loadInitialContent();
});