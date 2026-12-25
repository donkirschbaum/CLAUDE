import express from "express";
import path from "node:path";
import { fileURLToPath } from "node:url";
const __dirname=path.dirname(fileURLToPath(import.meta.url));
const app=express(); app.use(express.json({limit:"1mb"})); app.use(express.static(path.join(__dirname,"public")));
app.get("/api/health",(req,res)=>res.json({ok:true,provider:"elevenlabs",configured:Boolean(process.env.ELEVENLABS_API_KEY)}));
app.post("/api/tts",async(req,res)=>{
  try{
    const {text,voiceId,modelId="eleven_multilingual_v2",stability=0.48,similarityBoost=0.78,speed=1}=req.body||{};
    if(!process.env.ELEVENLABS_API_KEY)return res.status(503).json({error:"ELEVENLABS_API_KEY is not configured on the server."});
    if(typeof text!=="string"||!text.trim()||text.length>2500)return res.status(400).json({error:"Enter text between 1 and 2500 characters."});
    if(!voiceId)return res.status(400).json({error:"Select a licensed voice ID in the server configuration."});
    const response=await fetch("https://api.elevenlabs.io/v1/text-to-speech/"+encodeURIComponent(voiceId),{
      method:"POST",headers:{"xi-api-key":process.env.ELEVENLABS_API_KEY,"Content-Type":"application/json","Accept":"audio/mpeg"},
      body:JSON.stringify({text:text.trim(),model_id:modelId,voice_settings:{stability,similarity_boost:similarityBoost,speed}})
    });
    if(!response.ok){const detail=await response.text();return res.status(response.status).json({error:"TTS provider error",detail:detail.slice(0,1200)});}
    res.set("Content-Type","audio/mpeg");res.set("Cache-Control","no-store");res.send(Buffer.from(await response.arrayBuffer()));
  }catch(e){res.status(500).json({error:"TTS request failed",detail:e.message});}
});
const port=process.env.PORT||3000;app.listen(port,()=>console.log("STUDIO HOUSE VOCAL listening on "+port));