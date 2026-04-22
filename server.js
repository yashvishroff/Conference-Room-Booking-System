const express = require('express');
const { execFile } = require('child_process');
const path = require('path');

const app = express();

app.use(express.json()); 
app.use(express.static('public'));

const C_BINARY = path.join(__dirname, 'booker.exe'); 

app.post('/api/auth', (req, res) => {
    const { action, username, password } = req.body;
    
    if (!username || !password || (action !== 'login' && action !== 'register')) {
        return res.status(400).json({ status: "error", message: "Invalid credentials" });
    }

    execFile(C_BINARY, [action, username, password], (error, stdout, stderr) => {
        if (error) return res.status(500).json({ status: "error", message: "Backend error" });
        res.json(JSON.parse(stdout)); 
    });
});

app.get('/api/schedule', (req, res) => {
    execFile(C_BINARY, ['get_schedule'], (error, stdout, stderr) => {
        if (error) return res.status(500).json({ status: "error", message: "Backend error" });
        res.json(JSON.parse(stdout));
    });
});

app.post('/api/book', (req, res) => {
    const { room, slot, username } = req.body;
    
    if (room === undefined || slot === undefined || !username) {
        return res.status(400).json({ status: "error", message: "Missing fields" });
    }

    execFile(C_BINARY, ['book', room.toString(), slot.toString(), username], (error, stdout, stderr) => {
        if (error) return res.status(500).json({ status: "error", message: "Backend error" });
        res.json(JSON.parse(stdout));
    });
});

app.post('/api/cancel', (req, res) => {
    const { room, slot, username } = req.body;
    
    if (room === undefined || slot === undefined || !username) {
        return res.status(400).json({ status: "error", message: "Missing fields" });
    }

    execFile(C_BINARY, ['cancel', room.toString(), slot.toString(), username], (error, stdout, stderr) => {
        if (error) return res.status(500).json({ status: "error", message: "Backend error" });
        res.json(JSON.parse(stdout));
    });
});

const PORT = process.env.PORT || 3000;
app.listen(PORT, () => {
    console.log(`Test Server running on http://localhost:${PORT}`);
});