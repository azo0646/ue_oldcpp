import argparse,csv,json
from statistics import mean

def summarize(rows):
    result={}
    for mode in sorted({r['mode'] for r in rows}):
        group=[r for r in rows if r['mode']==mode]
        n=len(group); steps=sum(int(r['steps']) for r in group); reward=sum(float(r['reward_sum']) for r in group)
        result[mode]={'episodes':n,'success_rate_percent':100*sum(r['outcome']=='success' for r in group)/n,'failure_rate_percent':100*sum(r['outcome']=='failure' for r in group)/n,'timeout_rate_percent':100*sum(r['outcome']=='timeout' for r in group)/n,'avg_reward_per_step':reward/steps if steps else None,'avg_reward_sum':reward/n,'avg_discounted_return':mean(float(r['discounted_return']) for r in group),'avg_episode_len':steps/n}
    return result
if __name__=='__main__':
    parser=argparse.ArgumentParser();parser.add_argument('csv');args=parser.parse_args()
    with open(args.csv,encoding='utf-8-sig',newline='') as f: print(json.dumps(summarize(list(csv.DictReader(f))),indent=2))
