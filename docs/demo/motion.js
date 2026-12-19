'use strict';
(() => {
  const reduced=matchMedia('(prefers-reduced-motion: reduce)');
  const finePointer=matchMedia('(hover: hover) and (pointer: fine)');
  const ease='cubic-bezier(.22,1,.36,1)';
  const animated=new WeakSet();
  const selector='.section-heading,.feature,.tool,.story-copy,.video-card,.download>h2';
  let motionPaused=reduced.matches,openingDone=false;
  const animateEntrance=(el,delay=0)=>{
    if(motionPaused||reduced.matches)return;
    el.animate([{opacity:.96,transform:'translate3d(0,12px,0)'},{opacity:1,transform:'translate3d(0,0,0)'}],{duration:520,delay,easing:ease});
  };
  const reveals=new IntersectionObserver(entries=>{
    for(const entry of entries){
      if(!entry.isIntersecting||!openingDone)continue;
      reveals.unobserve(entry.target);
      if(animated.has(entry.target))continue;
      animated.add(entry.target);
      animateEntrance(entry.target,Number(entry.target.dataset.motionDelay||0));
    }
  },{threshold:.06});
  function observeContent(root=document){
    const elements=[...(root.matches?.(selector)?[root]:[]),...root.querySelectorAll(selector)];
    for(const el of elements){
      if(animated.has(el))continue;
      if(el.matches('.feature,.tool'))el.dataset.motionDelay=String(([...el.parentElement.children].indexOf(el)%3)*45);
      reveals.observe(el);
    }
  }
  const contentObserver=new MutationObserver(records=>{
    if(!openingDone)return;
    for(const record of records)for(const node of record.addedNodes)if(node.nodeType===1)observeContent(node);
  });
  for(const id of ['#catalog','#featured']){const mount=document.querySelector(id);if(mount)contentObserver.observe(mount,{childList:true});}
  let motionToggle=null;
  function setMotion(paused){
    motionPaused=paused;document.body.classList.toggle('motion-paused',paused);
    if(motionToggle){
      motionToggle.innerHTML='<svg viewBox="0 0 24 24" aria-hidden="true">'+(paused?'<path d="m8 5 11 7-11 7z"/>':'<rect x="6" y="5" width="4" height="14" rx="1"/><rect x="14" y="5" width="4" height="14" rx="1"/>')+'</svg>';
      motionToggle.setAttribute('aria-label',paused?'Resume visual motion':'Pause visual motion');motionToggle.setAttribute('aria-pressed',String(paused));
    }
    if(paused&&hero){hero.style.setProperty('--tilt-x','0');hero.style.setProperty('--tilt-y','0');}
  if(paused)for(const animation of document.getAnimations()){
      if(animation.effect?.target?.closest?.('#site-intro'))continue;
      if(animation.effect?.getTiming().iterations!==Infinity)animation.finish();
    }
    document.dispatchEvent(new Event('visual-motion-change'));updateScroll();
  }
  const links=[...document.querySelectorAll('#main-navigation a')];
  const navSections=[...document.querySelectorAll('#sound,#collection,#watch,#whats-new,#download')];
  function updateNavigation(){
    const height=document.querySelector('header').offsetHeight,probe=height+(innerHeight-height)*.35;
    let current='';for(const section of navSections)if(section.getBoundingClientRect().top<=probe)current='#'+section.id;
    for(const link of links){const active=link.hash===current;link.classList.toggle('is-current',active);if(active)link.setAttribute('aria-current','location');else link.removeAttribute('aria-current');}
  }
  const hero=document.querySelector('.hero');
  let scrollFrame=0,heroVisible=true;
  new IntersectionObserver(entries=>{heroVisible=entries[0].isIntersecting;document.body.classList.toggle('hero-in-view',heroVisible);}).observe(hero);
  if(hero){
    let pointerFrame=0;
    hero.addEventListener('pointermove',event=>{
      if(motionPaused||reduced.matches||!finePointer.matches)return;
      if(pointerFrame)return;
      pointerFrame=requestAnimationFrame(()=>{
        pointerFrame=0;const rect=hero.getBoundingClientRect();
        const px=Math.max(0,Math.min(1,(event.clientX-rect.left)/rect.width));
        const py=Math.max(0,Math.min(1,(event.clientY-rect.top)/rect.height));
        hero.style.setProperty('--spot-x',(px*100).toFixed(1)+'%');hero.style.setProperty('--spot-y',(py*100).toFixed(1)+'%');
        hero.style.setProperty('--tilt-x',((px-.5)*2).toFixed(3));hero.style.setProperty('--tilt-y',((py-.5)*2).toFixed(3));
      });
    },{passive:true});
    hero.addEventListener('pointerleave',()=>{if(reduced.matches||!finePointer.matches)return;hero.style.setProperty('--tilt-x','0');hero.style.setProperty('--tilt-y','0');hero.style.setProperty('--spot-x','68%');hero.style.setProperty('--spot-y','38%');});
  }
  function updateScroll(){
    scrollFrame=0;updateNavigation();
    const y=scrollY,total=document.documentElement.scrollHeight-innerHeight;
    document.documentElement.style.setProperty('--reading-progress',String(total>0?y/total:0));document.body.classList.toggle('page-scrolled',y>30);
    if(!motionPaused&&!reduced.matches&&finePointer.matches&&heroVisible){hero.style.setProperty('--hero-drift',Math.min(y*.04,24)+'px');hero.style.setProperty('--logo-drift',Math.min(y*.018,10)+'px');}
  }
  function requestScrollUpdate(){if(!scrollFrame)scrollFrame=requestAnimationFrame(updateScroll);}
  addEventListener('scroll',requestScrollUpdate,{passive:true});addEventListener('resize',requestScrollUpdate);
  new ResizeObserver(requestScrollUpdate).observe(document.querySelector('main'));
  Promise.resolve(window.skaziOpeningReady).then(()=>{
    openingDone=true;
    const revealHero=(selector,delay,options={})=>{
      const el=document.querySelector(selector);if(!el||motionPaused||reduced.matches)return;
      const rect=el.getBoundingClientRect();if(rect.bottom<=0||rect.top>=innerHeight)return;
      el.animate([{opacity:0,transform:`translate3d(0,${options.y??18}px,0) scale(${options.scale??1})`},{opacity:1,transform:'translate3d(0,0,0) scale(1)'}],{duration:options.duration??760,delay,easing:ease,fill:'backwards'});
    };
    revealHero('.hero-wordmark',0,{y:22,scale:.97,duration:900});
    revealHero('.hero-copy>.eyebrow',120,{y:14});
    revealHero('.hero-copy>h1',180,{y:24,duration:840});
    revealHero('.hero-copy>.intro',280,{y:18});
    revealHero('.hero-copy>.actions',340,{y:18});
    revealHero('.hero-facts',410,{y:14});
    const art=document.querySelector('.hero-art');
    if(art&&!motionPaused&&!reduced.matches&&art.getBoundingClientRect().bottom>0)art.animate([{opacity:0,transform:'scale(1.045)'},{opacity:1,transform:'scale(1)'}],{duration:1100,delay:60,easing:ease,fill:'backwards'});
    observeContent();requestScrollUpdate();
  });
  setMotion(motionPaused);
  reduced.addEventListener('change',()=>setMotion(reduced.matches));
})();
