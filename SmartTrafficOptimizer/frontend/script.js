// State
let graphData = { cities: [], edges: [] };
let canvas, ctx;

// DOM Elements
const sourceInput = document.getElementById('source');
const destInput = document.getElementById('dest');
const suggestionsList = document.getElementById('suggestions-list');
const trafficSlider = document.getElementById('traffic-slider');
const trafficValue = document.getElementById('traffic-value');
const findRouteBtn = document.getElementById('find-route-btn');
const resultBox = document.getElementById('result-box');
const errorBox = document.getElementById('error-box');
const loading = document.getElementById('loading');

const costDisplay = document.getElementById('cost-display');
const reasonDisplay = document.getElementById('reason-display');
const pathDisplay = document.getElementById('path-display');
const trafficBadge = document.getElementById('traffic-badge');

let currentActiveInput = null;
let currentPath = [];

// API Base URL
const API_BASE = 'http://localhost:8080';

// City hardcoded coordinates for visual representation
const cityPos = {
    "Mumbai": {x: 150, y: 500},
    "Surat": {x: 200, y: 350},
    "Pune": {x: 220, y: 550},
    "Bangalore": {x: 350, y: 700},
    "Chennai": {x: 500, y: 650},
    "Ahmedabad": {x: 180, y: 350},
    "Jaipur": {x: 300, y: 280},
    "Delhi": {x: 350, y: 150},
    "Agra": {x: 430, y: 220},
    "Lucknow": {x: 550, y: 280},
    "Kolkata": {x: 750, y: 400},
    "Hyderabad": {x: 450, y: 550}
};

async function init() {
    canvas = document.getElementById('mapCanvas');
    ctx = canvas.getContext('2d');
    
    // Handle Window Resize
    function resize() {
        canvas.width = window.innerWidth;
        canvas.height = window.innerHeight;
        drawGraph();
    }
    window.addEventListener('resize', resize);
    resize();

    // Fetch Graph structure from backend for canvas
    try {
        const response = await fetch(`${API_BASE}/graph`);
        if (response.ok) {
            graphData = await response.json();
            drawGraph();
        } else {
            console.error("Failed to load map data from backend.");
        }
    } catch (err) {
        console.error("Could not reach backend API.", err);
    }

    setupEventListeners();
}

function setupEventListeners() {
    trafficSlider.addEventListener('input', (e) => {
        trafficValue.innerText = e.target.value;
        if (currentPath.length > 0) {
            fetchRoute();
        }
    });

    sourceInput.addEventListener('focus', () => { currentActiveInput = sourceInput; showSuggestions(sourceInput.value); });
    destInput.addEventListener('focus', () => { currentActiveInput = destInput; showSuggestions(destInput.value); });

    sourceInput.addEventListener('input', (e) => showSuggestions(e.target.value));
    destInput.addEventListener('input', (e) => showSuggestions(e.target.value));

    // Hide autocomplete on outside click
    document.addEventListener('click', (e) => {
        if (!e.target.closest('.search-container')) {
            suggestionsList.classList.add('hidden');
        }
    });

    findRouteBtn.addEventListener('click', fetchRoute);
}

function showSuggestions(query) {
    suggestionsList.innerHTML = '';
    const val = query.toLowerCase();
    
    if (!val) {
        suggestionsList.classList.add('hidden');
        return;
    }

    const matches = graphData.cities.filter(city => city.toLowerCase().includes(val));
    
    if (matches.length === 0) {
        suggestionsList.classList.add('hidden');
        return;
    }
    
    matches.forEach(city => {
        const li = document.createElement('li');
        li.className = 'suggestion-item';
        li.innerText = city;
        li.addEventListener('click', () => {
            if (currentActiveInput) {
                currentActiveInput.value = city;
                suggestionsList.classList.add('hidden');
            }
        });
        suggestionsList.appendChild(li);
    });
    
    suggestionsList.classList.remove('hidden');
}

async function fetchRoute() {
    const source = sourceInput.value.trim();
    const dest = destInput.value.trim();
    const traffic = trafficSlider.value;

    if (!source || !dest) return;

    // Reset layout
    errorBox.classList.add('hidden');
    resultBox.classList.add('hidden');
    loading.classList.remove('hidden');

    try {
        const response = await fetch(`${API_BASE}/route?source=${encodeURIComponent(source)}&dest=${encodeURIComponent(dest)}&traffic=${traffic}`);
        const data = await response.json();

        loading.classList.add('hidden');

        if (response.ok) {
            displayResult(data);
            currentPath = data.path;
            animatePathCreation();
        } else {
            showError(data.error || "Failed to find optimal route.");
            currentPath = [];
            drawGraph();
        }
    } catch (err) {
        loading.classList.add('hidden');
        showError("Backend server is not reachable.");
        currentPath = [];
        drawGraph();
    }
}

function displayResult(data) {
    costDisplay.innerText = `Total Cost: ${data.cost}`;
    reasonDisplay.innerText = data.reason;
    
    if (data.reason.includes("traffic") || document.getElementById('traffic-slider').value > 0) {
        trafficBadge.innerText = "Traffic Adjusted";
        trafficBadge.style.background = "#feeded";
        trafficBadge.style.color = "var(--accent-red)";
    } else {
        trafficBadge.innerText = "Optimal";
        trafficBadge.style.background = "#e6f4ea";
        trafficBadge.style.color = "var(--accent-green)";
    }

    pathDisplay.innerHTML = '';
    data.path.forEach((city, index) => {
        const node = document.createElement('div');
        node.className = 'path-node';
        node.innerText = city;
        pathDisplay.appendChild(node);

        if (index < data.path.length - 1) {
            const connector = document.createElement('div');
            connector.className = 'path-connector';
            pathDisplay.appendChild(connector);
        }
    });

    resultBox.classList.remove('hidden');
}

function showError(msg) {
    document.getElementById('error-message').innerText = msg;
    errorBox.classList.remove('hidden');
}

// Canvas Visuals
let animProgress = 0;
let animReq;

function drawGraph() {
    ctx.clearRect(0, 0, canvas.width, canvas.height);
    
    // Center map slightly to right to accommodate UI
    ctx.save();
    ctx.translate(canvas.width / 2 - 400 + 200, canvas.height / 2 - 400);

    // Grid nodes & edges background
    ctx.lineWidth = 2;
    graphData.edges.forEach(edge => {
        const u = cityPos[edge.u];
        const v = cityPos[edge.v];
        if (!u || !v) return;
        
        ctx.beginPath();
        ctx.moveTo(u.x, u.y);
        ctx.lineTo(v.x, v.y);
        ctx.strokeStyle = '#dadce0';
        ctx.stroke();

        const midX = (u.x + v.x) / 2;
        const midY = (u.y + v.y) / 2;
        ctx.fillStyle = '#9aa0a6';
        ctx.font = '10px Inter';
        ctx.fillText(edge.weight, midX, midY - 6);
    });

    graphData.cities.forEach(city => {
        const pos = cityPos[city];
        if (!pos) return;
        
        ctx.beginPath();
        ctx.arc(pos.x, pos.y, 6, 0, Math.PI * 2);
        ctx.fillStyle = '#ffffff';
        ctx.fill();
        ctx.lineWidth = 2;
        ctx.strokeStyle = '#5f6368';
        ctx.stroke();

        ctx.fillStyle = '#202124';
        ctx.font = '12px Inter';
        ctx.fillText(city, pos.x + 10, pos.y + 4);
    });

    // Draw optimized active path
    if (currentPath.length > 1) {
        ctx.lineWidth = 4;
        ctx.strokeStyle = 'rgba(26,115,232, 0.6)';
        
        ctx.beginPath();
        const start = cityPos[currentPath[0]];
        if(start) ctx.moveTo(start.x, start.y);

        let totalSegments = currentPath.length - 1;
        let drawnSegments = Math.floor(animProgress * totalSegments);
        let partialSegment = (animProgress * totalSegments) - drawnSegments;

        for (let i = 0; i < drawnSegments; i++) {
            const pos = cityPos[currentPath[i+1]];
            if(pos) ctx.lineTo(pos.x, pos.y);
        }

        if (drawnSegments < totalSegments) {
            const p1 = cityPos[currentPath[drawnSegments]];
            const p2 = cityPos[currentPath[drawnSegments+1]];
            if (p1 && p2) {
                const curX = p1.x + (p2.x - p1.x) * partialSegment;
                const curY = p1.y + (p2.y - p1.y) * partialSegment;
                ctx.lineTo(curX, curY);
            }
        }
        ctx.stroke();

        // Highlight active nodes
        currentPath.forEach((city, idx) => {
            if (idx <= drawnSegments || (idx === drawnSegments + 1 && partialSegment > 0)) {
                const pos = cityPos[city];
                if (!pos) return;

                ctx.beginPath();
                ctx.arc(pos.x, pos.y, 8, 0, Math.PI * 2);
                ctx.fillStyle = idx === 0 ? '#1a73e8' : (idx === currentPath.length-1 ? '#ea4335' : '#ffffff');
                ctx.fill();
                ctx.lineWidth = 2;
                ctx.strokeStyle = idx === 0 ? '#1a73e8' : (idx === currentPath.length-1 ? '#ea4335' : '#1a73e8');
                ctx.stroke();
            }
        });
    }
    
    ctx.restore();
}

function animatePathCreation() {
    animProgress = 0;
    if (animReq) cancelAnimationFrame(animReq);
    
    function step() {
        animProgress += 0.025;
        if (animProgress > 1) animProgress = 1;
        drawGraph();
        if (animProgress < 1) {
            animReq = requestAnimationFrame(step);
        }
    }
    step();
}

window.onload = init;
