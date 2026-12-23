import tkinter as tk

def run_gui():
    window = tk.Tk()

    window.mainloop()

def init_gui(window):
    window.title("Aero RT Scene Builder")
    window.geometry("1280x720")

    label = tk.Label(window, text="Hello!")
    label.pack()

