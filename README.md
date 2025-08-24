# 💬 Chat Application (TCP/IP) in C

This project is a **Client–Server Chat Application** implemented in C using **sockets (TCP/IP)**.  
It allows multiple clients to connect to a central server and exchange messages in real time.  

This work was developed as part of my programming journey at **UM6P (Université Mohammed VI Polytechnique)**.  

---

## 🚀 Features
- Multi-client chat over TCP/IP  
- Simple **Command Line Interface (CLI)**  
- Real-time message broadcasting  
- Lightweight and efficient (low-level C)  
- Educational project demonstrating **network programming** concepts  

---

## 🛠️ Compilation

Compile the server and client using `gcc`:

```bash
gcc server.c -o server
gcc client.c -o client
```

Or simply run the provided script:

```bash
./run.sh
```

---

## ▶️ Usage

1. **Start the server** (example with port 5000):

```bash
./server 5000
```

2. **Start one or more clients**:

```bash
./client 127.0.0.1 5000 anas
./client 127.0.0.1 5000 sara
```

---

## ⚡ Auto-Start Script

To automate everything, use:

```bash
./start_chat.sh
```

This will:
- Compile the project  
- Launch the server in a new terminal  
- Launch 2 clients (`anas` and `sara`) in separate terminals  

---

## 📸 Example Run

<p align="center">
  <img src="https://upload.wikimedia.org/wikipedia/commons/3/3a/TCP_connection_diagram.png" alt="TCP/IP Chat Example" width="500"/>
</p>

---

## 👨‍💻 Author

**Anas Settaf**  
Université Mohammed VI Polytechnique (UM6P)  

📫 [GitHub](https://github.com/ansettaf)  

---

## 📚 Learning Outcomes

Through this project, I practiced:
- Low-level socket programming in C  
- Process management with multiple clients  
- Real-time communication and networking basics  
