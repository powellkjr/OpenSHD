// Keep browser-specific storage and device access out of the view and protocol.
export const session = {
  get(key) {
    try { return sessionStorage.getItem('shd.' + key); }
    catch { return null; }
  },
  set(key, value) {
    try {
      if (value === null) sessionStorage.removeItem('shd.' + key);
      else sessionStorage.setItem('shd.' + key, value);
    } catch { /* Private browsing can restrict storage. Pair again after a reload. */ }
  }
};

export const haptics = {
  supported: typeof navigator.vibrate === 'function',
  pulse() {
    if (this.supported && !document.hidden && session.get('vibration') === 'on') {
      navigator.vibrate(40);
    }
  }
};
