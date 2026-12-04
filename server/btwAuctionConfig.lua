return {
 allowedCell="", -- GUI trading is available in every location.
 legacyCell="Balmora, Dralasa Nithryon: Pawnbroker", -- own old stock pickup only
 disallowedDropCells={"Dark Nebula Chamber","Twilight Test"},
 reservationSeconds=20,
 syncSeconds=2, -- minimum fence; native inventory SET ACK is also mandatory
 tickMilliseconds=1000,
 auctionDurations={900,3600,21600,86400}, -- 15 min, 1 h, 6 h, 24 h
 bidStepPercent=5,
 bidStepMinimum=1,
 pageSize=14,
 prefix="custom/MarketPlace/BTWAuction",
 blacklist="custom/quests_items.json",
 currencies={
  {id="gold_001",name="Дрейки"},
  {id="clas_pieces",name="Обрывки двемеров"},
  {id="w_wave_orb",name="Золотые сферы"},
  {id="arm_orb",name="Кристаллы магии"},
  {id="aaa_nerevar_fallen_39_2",name="Сферы испытаний"}
 }
}
